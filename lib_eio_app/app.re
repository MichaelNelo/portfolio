exception Exit_app;

module Make = (D: Tui.Driver.S) => {
  module Cmd = {
    type t('msg) = list((~sw: Eio.Switch.t) => option('msg));

    let none = [];
    let make = f => [(~sw) => Some(f(~sw))];
    let batch = List.concat;
  };

  let exit = () => raise(Exit_app);

  type main_race_result('msg) = [
    | `RenderFinished(Tui.Render.Frame.active('msg))
    | `Update(list('msg))
    | `FocusChanged(Tui.Focus.key, list('msg))
    | `HoverChanged(list('msg))
    | `Exit
  ];

  type finish_result('msg) = [
    main_race_result('msg)
    | `SubscriptionsReported(list('msg))
  ];

  let ord: [< finish_result('msg)] => int =
    fun
    | `Exit => (-1)
    | `FocusChanged(_, _) => 0
    | `HoverChanged(_) => 1
    | `RenderFinished(_) => 2
    | `SubscriptionsReported(_) => 3
    | `Update(_) => 4;

  let reduce_msgs = (update, state, msgs) =>
    List.fold_left(
      ((state, cmds), msg) => {
        let (state', cmd) = update(state, msg);
        (state', [cmd, ...cmds]);
      },
      (state, []),
      msgs,
    );

  let run = (~init, ~view, ~subscriptions, ~update) => {
    let driver = D.make();

    Eio.Switch.run(sw => {
      let subs_stream = Eio.Stream.create(0);
      let cmd_stream: Eio.Stream.t(list('msg)) = Eio.Stream.create(0);
      let focus_key = ref(Tui.Focus.empty);
      let mouse_pos = ref(None);
      let is_first_render = ref(true);
      let last_hoverables: ref(list(Tui.Render.hoverable_region)) = ref([]);

      let handle_exit = () => exit();

      let exec_cmds = cmds =>
        List.iter(
          cmd =>
            Eio.Fiber.fork(~sw, () =>
              switch (cmd(~sw)) {
              | Some(msg) => Eio.Stream.add(cmd_stream, [msg])
              | None => ()
              }
            ),
          cmds,
        );

      let find_cached_hover = () => {
        let (mx, my) = Option.value(mouse_pos^, ~default=(0, 0));
        let check_bounds = ({ Tui.Render.bounds: (bx, by, w, h), _ }) =>
          mx >= bx && mx < bx + w && my >= by && my < by + h;
        let compare_z = (a, b) =>
          Int.compare(b.Tui.Render.z_index, a.Tui.Render.z_index);
        last_hoverables^
        |> List.filter(check_bounds)
        |> List.stable_sort(compare_z)
        |> (
          fun
          | [first, ..._] => Some(first)
          | [] => None
        );
      };

      let poll_updates = (prev_hover, frame) => {
        let poll_events = () => {
          let rec go = () => {
            let events = D.poll_events(driver);
            switch (
              Tui.Render.Frame.process_events(
                frame,
                ~prev_hover,
                ~hover_source=`External(last_hoverables^),
                events,
              )
            ) {
            | Some(`Messages(msgs)) =>
              mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
              `Update(msgs);
            | Some(`Exit) => `Exit
            | Some(`FocusChanged(key, msgs)) =>
              mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
              `FocusChanged((key, msgs));
            | Some(`HoverChanged(msgs)) =>
              mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
              `HoverChanged(msgs);
            | None => go()
            };
          };
          go();
        };

        let poll_cmds = () => `Update(Eio.Stream.take(cmd_stream));

        let combine = (event_result, cmd_result) =>
          switch (event_result, cmd_result) {
          | (`Exit, _) => `Exit
          | (`FocusChanged(key, msgs), `Update(cmd_msgs)) =>
            `FocusChanged((key, msgs @ cmd_msgs))
          | (`HoverChanged(msgs), `Update(cmd_msgs)) =>
            `HoverChanged(msgs @ cmd_msgs)
          | (`Update(msgs), `Update(cmd_msgs)) => `Update(msgs @ cmd_msgs)
          | _ => event_result
          };

        Eio.Fiber.first(~combine, poll_events, poll_cmds);
      };

      let process_update = (state, msgs) => {
        let (state', cmds) = reduce_msgs(update, state, msgs);
        exec_cmds(Cmd.batch(cmds));
        state';
      };

      let take_subscriptions = () =>
        `SubscriptionsReported(Eio.Stream.take(subs_stream));

      let do_render = state => {
        let (width, height) = D.term_size(driver);
        let focus_selector =
          if (is_first_render^) {
            Tui.Focus.by_priority(1);
          } else {
            Tui.Focus.by_key(focus_key^);
          };
        let prev_focus =
          if (is_first_render^) {
            is_first_render := false;
            None;
          } else {
            Some(focus_key^);
          };
        let render = () =>
          Tui.Render.Frame.with_frame(
            ~width,
            ~height,
            ~focus=focus_selector,
            ~mouse_pos=mouse_pos^,
            ~on_render=Eio.Fiber.yield,
            frame => {
              let image =
                Tui.Render.Frame.draw(frame, ~prev_focus?, ctx =>
                  Tui.Component.render(view(state), ctx)
                );

              let { Tui.Render.Frame.focus, _ } =
                Tui.Render.Frame.result(frame);
              focus_key := focus;
              last_hoverables := Tui.Render.Frame.get_hoverable_regions(frame);

              D.render(driver, image);
              frame;
            },
          );

        switch (render()) {
        | frame => `RenderFinished(frame)
        | exception (Eio.Cancel.Cancelled(_) as exn) =>
          D.clear(driver);
          raise(exn);
        };
      };

      Eio.Fiber.fork(~sw, () => subscriptions(init, subs_stream));

      let rec go = state => {
        D.clear(driver);

        let current_hover = find_cached_hover();
        let operations =
          List.sort((a, b) => Int.compare(ord(a), ord(b))) @@
          Eio.Fiber.n_any([
            () => (do_render(state) :> finish_result('msg)),
            () => {
              let (width, height) = D.term_size(driver);
              Tui.Render.Frame.with_frame(
                ~width,
                ~height,
                ~focus=Tui.Focus.by_key(focus_key^),
                ~mouse_pos=mouse_pos^,
                frame =>
                (poll_updates(current_hover, frame) :> finish_result('msg))
              );
            },
            () => (take_subscriptions() :> finish_result('msg)),
          ]);

        let continue_with = (_frame, msgs) => {
          go(process_update(state, msgs));
        };

        switch (operations) {
        | [`Exit, ..._] => handle_exit()

        | [`FocusChanged(p, msgs), ..._] =>
          focus_key := p;
          go(process_update(state, msgs));

        | [`HoverChanged(msgs), ..._] => go(process_update(state, msgs))

        | [`RenderFinished(frame)] =>
          let curr_hover = Tui.Render.Frame.find_topmost_hover(frame);
          switch (poll_updates(curr_hover, frame)) {
          | `Exit => handle_exit()
          | `FocusChanged(p, msgs) =>
            focus_key := p;
            continue_with(frame, msgs);
          | `HoverChanged(msgs) => continue_with(frame, msgs)
          | `Update(msgs) => continue_with(frame, msgs)
          };

        | [`RenderFinished(frame), `Update(msgs)]
        | [`RenderFinished(frame), `HoverChanged(msgs)] =>
          continue_with(frame, msgs)

        | [
            `RenderFinished(frame),
            `Update(msgs),
            `SubscriptionsReported(sub_msgs),
          ]
        | [
            `RenderFinished(frame),
            `HoverChanged(msgs),
            `SubscriptionsReported(sub_msgs),
          ] =>
          continue_with(frame, msgs @ sub_msgs)

        | [`Update(msgs)] =>
          let state = process_update(state, msgs);
          let `RenderFinished(frame) = do_render(state);
          mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
          go(state);

        | [`Update(msgs), `SubscriptionsReported(sub_msgs)] =>
          let state = process_update(state, msgs @ sub_msgs);
          let `RenderFinished(frame) = do_render(state);
          mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
          go(state);

        | [`SubscriptionsReported(sub_msgs)] =>
          let state = process_update(state, sub_msgs);
          let `RenderFinished(frame) = do_render(state);
          let curr_hover = Tui.Render.Frame.find_topmost_hover(frame);
          switch (poll_updates(curr_hover, frame)) {
          | `Exit => handle_exit()
          | `FocusChanged(p, msgs) =>
            focus_key := p;
            continue_with(frame, msgs);
          | `HoverChanged(msgs) => continue_with(frame, msgs)
          | `Update(msgs) => continue_with(frame, msgs)
          };

        | _ => assert(false)
        };
      };

      switch (go(init)) {
      | () => D.exit(driver)
      | exception Exit_app => D.exit(driver)
      };
    });
  };
};
