module Cmd = {
  type t('msg) = list(unit => option('msg));

  let none = [];
  let make = f => [() => Some(f())];
  let batch = List.concat;
};

let exit = () => Stdlib.exit(0);

let poll_until_msgs = (driver, prev_hover, frame) => {
  let rec go = () => {
    let events = Driver.poll_events(driver);
    switch (
      Tui.Render.Frame.process_events(frame, ~prev_hover, events)
    ) {
    | Some(result) => result
    | None => go()
    };
  };
  go();
};

let run = (~init, ~view, ~update) => {
  let pool = Domainslib.Task.setup_pool(~num_domains=3, ());
  let msg_queue: Queue.t('msg) = Queue.create();
  let queue_mutex = Mutex.create();

  let drain_queue = () => {
    Mutex.lock(queue_mutex);
    let msgs = Queue.fold((acc, msg) => [msg, ...acc], [], msg_queue);
    Queue.clear(msg_queue);
    Mutex.unlock(queue_mutex);
    List.rev(msgs);
  };

  let exec_cmds = cmds =>
    List.iter(
      cmd =>
        Domainslib.Task.async(pool, () =>
          switch (cmd()) {
          | Some(msg) =>
            Mutex.lock(queue_mutex);
            Queue.add(msg, msg_queue);
            Mutex.unlock(queue_mutex);
          | None => ()
          }
        )
        |> ignore,
      cmds,
    );

  let reduce_msgs = (state, msgs) =>
    List.fold_left(
      ((state, cmds), msg) => {
        let (state', cmd) = update(state, msg);
        (state', [cmd, ...cmds]);
      },
      (state, []),
      msgs,
    );

  let process_update = (state, msgs) => {
    let (state', cmds) = reduce_msgs(state, msgs);
    exec_cmds(Cmd.batch(cmds));
    state';
  };

  let driver = Driver.make();
  let last_mouse_pos = ref(None);

  let rec go = (state, prev_focus) => {
    let queued_msgs = drain_queue();
    let state =
      if (List.is_empty(queued_msgs)) {
        state;
      } else {
        process_update(state, queued_msgs);
      };

    let (width, height) = Driver.term_size(driver);

    Tui.Render.Frame.with_frame(
      ~width,
      ~height,
      ~focus=Tui.Focus.by_key(prev_focus),
      ~mouse_pos=last_mouse_pos^,
      frame => {
        let image =
          Tui.Render.Frame.draw(frame, ~prev_focus, ctx =>
            Tui.Component.render(view(state), ctx)
          );

        Driver.render(driver, image);

        let {Tui.Render.Frame.focus: current_focus, hover: current_hover} =
          Tui.Render.Frame.result(frame);

        switch (poll_until_msgs(driver, current_hover, frame)) {
        | `Exit =>
          Domainslib.Task.teardown_pool(pool);
          Driver.exit(driver);
        | `FocusChanged(new_focus, msgs) =>
          last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
          Driver.clear(driver);
          go(process_update(state, msgs), new_focus);
        | `HoverChanged(msgs) =>
          last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
          Driver.clear(driver);
          go(process_update(state, msgs), current_focus);
        | `Messages(msgs) =>
          last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
          Driver.clear(driver);
          go(process_update(state, msgs), current_focus);
        };
      },
    );
  };

  let (width, height) = Driver.term_size(driver);
  Tui.Render.Frame.with_frame(~width, ~height, frame => {
    let image =
      Tui.Render.Frame.draw(frame, ctx =>
        Tui.Component.render(view(init), ctx)
      );
    Driver.render(driver, image);

    let {Tui.Render.Frame.focus: initial_focus, hover: initial_hover} =
      Tui.Render.Frame.result(frame);

    switch (poll_until_msgs(driver, initial_hover, frame)) {
    | `Exit =>
      Domainslib.Task.teardown_pool(pool);
      Driver.exit(driver);
    | `FocusChanged(new_focus, msgs) =>
      last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
      Driver.clear(driver);
      go(process_update(init, msgs), new_focus);
    | `HoverChanged(msgs) =>
      last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
      Driver.clear(driver);
      go(process_update(init, msgs), initial_focus);
    | `Messages(msgs) =>
      last_mouse_pos := Tui.Render.Frame.snapshot(frame).mouse_pos;
      Driver.clear(driver);
      go(process_update(init, msgs), initial_focus);
    };
  });
};
