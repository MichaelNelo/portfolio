type focus_node('msg) = {
  key: Focus.key,
  handle_event: Event.t => list('msg),
};

type focus_list('msg) = {
  mutable selected_key: Focus.key,
  mutable collection: list(focus_node('msg)),
  initial_selector: Focus.selector,
};

type term_size = {
  width: int,
  height: int,
};

type info = {
  attributes: Notty.A.t,
  term_size,
};

type hoverable_region = {
  bounds: (int, int, int, int),
  z_index: int,
  focus_key: Focus.key,
};

type interaction_snapshot = {
  hoverables: list(hoverable_region),
  mouse_pos: option((int, int)),
};

type root_ctx('msg) = {
  info,
  on_render: unit => unit,
  focus_list: focus_list('msg),
  hoverable_regions: ref(list(hoverable_region)),
  mouse_pos: ref(option((int, int))),
};

/** GADT context: Root holds state, Derived maps messages, Offset tracks position */
type ctx('msg) =
  | Root(root_ctx('msg)): ctx('msg)
  | Derived({
      parent: ctx('parent_msg),
      f: 'child_msg => 'parent_msg,
    })
    : ctx('child_msg)
  | Offset({
      parent: ctx('msg),
      delta: (int, int),
      z_delta: int,
    })
    : ctx('msg);

let find_index_by_key = (focus_list, key) => {
  let rec go = (i, lst) =>
    switch (lst) {
    | [] => None
    | [node, ...rest] =>
      if (Focus.eq(key, node.key)) {
        Some(i);
      } else {
        go(i + 1, rest);
      }
    };
  go(0, focus_list.collection);
};

let find_by_selector = (focus_list, selector) => {
  let rec go = lst =>
    switch (lst) {
    | [] => None
    | [node, ...rest] =>
      if (Focus.matches(selector, node.key)) {
        Some(node.key);
      } else {
        go(rest);
      }
    };
  go(focus_list.collection);
};

let get_selected_index = focus_list =>
  switch (find_index_by_key(focus_list, focus_list.selected_key)) {
  | Some(i) => i
  | None => 0
  };

let sort_focus_list = focus_list => {
  focus_list.collection =
    List.sort(
      ({ key: a, _ }, { key: b, _ }) =>
        Int.compare(Focus.priority(a), Focus.priority(b)),
      focus_list.collection,
    );
};

let select_initial_focus_in_root = focus_list =>
  switch (focus_list.collection) {
  | [] =>
    focus_list.selected_key = Focus.empty;
    Focus.empty;
  | [first, ..._] =>
    switch (find_by_selector(focus_list, focus_list.initial_selector)) {
    | Some(key) =>
      focus_list.selected_key = key;
      key;
    | None =>
      focus_list.selected_key = first.key;
      first.key;
    }
  };

let set_focus_in_root = (focus_list, desired_key) =>
  switch (focus_list.collection) {
  | [] =>
    focus_list.selected_key = Focus.empty;
    Focus.empty;
  | _ =>
    switch (find_index_by_key(focus_list, desired_key)) {
    | Some(_) when !Focus.is_empty(desired_key) =>
      focus_list.selected_key = desired_key;
      desired_key;
    | _ => select_initial_focus_in_root(focus_list)
    }
  };

let next_focus_in_root = focus_list => {
  let len = List.length(focus_list.collection);
  if (len > 0) {
    let current_idx = get_selected_index(focus_list);
    let next_idx = Int.rem(current_idx + 1, len);
    let next_node = List.nth(focus_list.collection, next_idx);
    focus_list.selected_key = next_node.key;
  };
};

let prev_focus_in_root = focus_list => {
  let len = List.length(focus_list.collection);
  if (len > 0) {
    let current_idx = get_selected_index(focus_list);
    let prev_idx = current_idx - 1 < 0 ? len - 1 : current_idx - 1;
    let prev_node = List.nth(focus_list.collection, prev_idx);
    focus_list.selected_key = prev_node.key;
  };
};

/** Find topmost hoverable at mouse position (highest z_index wins) */
let find_topmost_hoverable = (hoverable_regions, mouse_pos) =>
  switch (mouse_pos) {
  | None => None
  | Some((mx, my)) =>
    let check_bounds = ({ bounds: (bx, by, w, h), _ }: hoverable_region) =>
      mx >= bx && mx < bx + w && my >= by && my < by + h;
    let compare_z = (a: hoverable_region, b: hoverable_region) =>
      Int.compare(b.z_index, a.z_index);
    hoverable_regions
    |> List.filter(check_bounds)
    |> List.stable_sort(compare_z)
    |> (
      fun
      | [first, ..._] => Some(first)
      | [] => None
    );
  };

module Component = {
  type view_info = {
    attributes: Notty.A.t,
    width: int,
    height: int,
    focused: bool,
    hovered: bool,
  };

  let of_root = root => Root(root);

  let with_position = (ctx, ~dx=0, ~dy=0, ~dz=0, ()) =>
    Offset({
      parent: ctx,
      delta: (dx, dy),
      z_delta: dz,
    });

  let cmap = (ctx, f) =>
    Derived({
      parent: ctx,
      f,
    });

  let rec get_offset: type msg. ctx(msg) => (int, int) =
    fun
    | Root(_) => (0, 0)
    | Derived({ parent, _ }) => get_offset(parent)
    | Offset({ parent, delta: (dx, dy), _ }) => {
        let (px, py) = get_offset(parent);
        (px + dx, py + dy);
      };

  let rec get_z_index: type msg. ctx(msg) => int =
    fun
    | Root(_) => 0
    | Derived({ parent, _ }) => get_z_index(parent)
    | Offset({ parent, z_delta, _ }) => get_z_index(parent) + z_delta;

  let rec get_mouse_pos: type msg. ctx(msg) => option((int, int)) =
    fun
    | Root({ mouse_pos, _ }) => mouse_pos^
    | Derived({ parent, _ }) => get_mouse_pos(parent)
    | Offset({ parent, _ }) => get_mouse_pos(parent);

  let rec is_focused: type msg. (ctx(msg), Focus.key) => bool =
          (ctx, key) =>
    switch (ctx) {
    | Root({ focus_list, _ }) =>
      if (Focus.is_empty(focus_list.selected_key)) {
        Focus.matches(focus_list.initial_selector, key);
      } else {
        Focus.eq(focus_list.selected_key, key);
      }
    | Derived({ parent, _ }) => is_focused(parent, key)
    | Offset({ parent, _ }) => is_focused(parent, key)
    };

  let rec add_event_handler
          : type msg. (Focus.key, Event.t => list(msg), ctx(msg)) => unit =
          (key, handle_event) =>
    fun
    | Root({ focus_list, _ }) =>
      focus_list.collection = [
        { key, handle_event },
        ...focus_list.collection,
      ]
    | Derived({ parent, f }) =>
      add_event_handler(
        key,
        Fun.compose(List.map(f), handle_event),
        parent,
      )
    | Offset({ parent, _ }) =>
      add_event_handler(key, handle_event, parent);

  let rec register_hoverable
          : type msg.
              (
                ctx(msg),
                ~focus_key: Focus.key,
                ~bounds: (int, int, int, int),
                ~z_index: int
              ) =>
              unit =
          (ctx, ~focus_key, ~bounds, ~z_index) => {
    let region = {
      bounds,
      z_index,
      focus_key,
    };
    switch (ctx) {
    | Root({ hoverable_regions, _ }) =>
      hoverable_regions := [region, ...hoverable_regions^]
    | Derived({ parent, _ }) =>
      register_hoverable(parent, ~focus_key, ~bounds, ~z_index)
    | Offset({ parent, _ }) =>
      register_hoverable(parent, ~focus_key, ~bounds, ~z_index)
    };
  };

  let rec invoke_on_render: type msg. ctx(msg) => unit =
    fun
    | Root({ on_render, _ }) => on_render()
    | Derived({ parent, _ }) => invoke_on_render(parent)
    | Offset({ parent, _ }) => invoke_on_render(parent);

  let make_view_info = (ctx, focus_key) => {
    let rec get_term_size: type msg. ctx(msg) => (int, int) =
      fun
      | Root({info, _}) => (info.term_size.width, info.term_size.height)
      | Derived({parent, _}) => get_term_size(parent)
      | Offset({parent, _}) => get_term_size(parent);

    let rec get_attributes: type msg. ctx(msg) => Notty.A.t =
      fun
      | Root({info, _}) => info.attributes
      | Derived({parent, _}) => get_attributes(parent)
      | Offset({parent, _}) => get_attributes(parent);

    let (width, height) = get_term_size(ctx);
    let focused = is_focused(ctx, focus_key);
    let hovered =
      switch (get_mouse_pos(ctx)) {
      | None => false
      | Some((mx, my)) =>
        let (ox, oy) = get_offset(ctx);
        mx >= ox && my >= oy;
      };

    {
      attributes: get_attributes(ctx),
      width,
      height,
      focused,
      hovered,
    };
  };

  let check_hover = (ctx, image) => {
    let w = Notty.I.width(image);
    let h = Notty.I.height(image);
    let (ox, oy) = get_offset(ctx);

    switch (get_mouse_pos(ctx)) {
    | None => false
    | Some((mx, my)) => mx >= ox && mx < ox + w && my >= oy && my < oy + h
    };
  };

  let register_focus = (ctx, key) =>
    add_event_handler(key, _ev => [], ctx);

  let register_interactive = (ctx, ~focus_key, ~image, handle_event) => {
    let w = Notty.I.width(image);
    let h = Notty.I.height(image);
    let (x, y) = get_offset(ctx);
    let z = get_z_index(ctx);
    let bounds = (x, y, w, h);

    add_event_handler(focus_key, handle_event, ctx);
    register_hoverable(ctx, ~focus_key, ~bounds, ~z_index=z);
  };
};

module Frame = {
  type active('msg) = root_ctx('msg);

  type result = {
    focus: Focus.key,
    hover: option(hoverable_region),
  };

  let with_frame =
      (
        type a,
        ~width,
        ~height,
        ~focus=Focus.by_priority(1),
        ~mouse_pos=None,
        ~on_render=Fun.const(),
        f: active('msg) => a,
      ) => {
    let root = {
      info: {
        attributes: Notty.A.empty,
        term_size: {
          width,
          height,
        },
      },
      on_render,
      focus_list: {
        selected_key: Focus.empty,
        collection: [],
        initial_selector: focus,
      },
      hoverable_regions: ref([]),
      mouse_pos: ref(mouse_pos),
    };

    f(root);
  };

  let draw = (active, ~prev_focus=?, render_fn) => {
    let ctx = Component.of_root(active);
    let image = render_fn(ctx);

    sort_focus_list(active.focus_list);
    let _ =
      switch (prev_focus) {
      | None => select_initial_focus_in_root(active.focus_list)
      | Some(key) => set_focus_in_root(active.focus_list, key)
      };

    image;
  };

  let result = active => {
    focus: active.focus_list.selected_key,
    hover:
      find_topmost_hoverable(active.hoverable_regions^, active.mouse_pos^),
  };

  let snapshot = active => {
    hoverables: active.hoverable_regions^,
    mouse_pos: active.mouse_pos^,
  };

  let find_topmost_hover = active =>
    find_topmost_hoverable(active.hoverable_regions^, active.mouse_pos^);

  let get_hoverable_regions = active => active.hoverable_regions^;

  type poll_result('msg) = [
    | `Exit
    | `FocusChanged(Focus.key, list('msg))
    | `HoverChanged(list('msg))
    | `Messages(list('msg))
  ];

  type hover_source = [
    | `Frame
    | `External(list(hoverable_region))
  ];

  type processing_state('msg) = {
    exit: bool,
    focus_changed: option(Focus.key),
    hover_changed: bool,
    messages: list('msg),
  };

  let process_events = (active, ~prev_hover, ~hover_source=`Frame, events) => {
    let find_hover = (~x, ~y) => {
      let hoverables =
        switch (hover_source) {
        | `Frame => active.hoverable_regions^
        | `External(list) => list
        };
      find_topmost_hoverable(hoverables, Some((x, y)));
    };

    let dispatch_event = event => {
      let focus_list = active.focus_list;
      switch (focus_list.collection) {
      | [] => []
      | _ =>
        let idx = get_selected_index(focus_list);
        let selected = List.nth(focus_list.collection, idx);
        selected.handle_event(event);
      };
    };

    let state_to_result = state =>
      if (state.exit) {
        Some(`Exit);
      } else {
        switch (state.focus_changed, state.hover_changed, state.messages) {
        | (Some(key), _, msgs) => Some(`FocusChanged((key, msgs)))
        | (None, true, msgs) => Some(`HoverChanged(msgs))
        | (None, false, []) => None
        | (None, false, msgs) => Some(`Messages(msgs))
        };
      };

    let process_single_event = (state, event) =>
      if (state.exit) {
        state;
      } else if (Event.is_exit_control(event)) {
        {...state, exit: true};
      } else {
        switch (Event.get_mouse_pos(event)) {
        | Some(pos) => active.mouse_pos := Some(pos)
        | None => ()
        };

        switch (event) {
        | `MouseMove(x, y) =>
          let curr_hover = find_hover(~x, ~y);
          let did_change =
            switch (prev_hover, curr_hover) {
            | (None, None) => false
            | (Some(_), None)
            | (None, Some(_)) => true
            | (Some(a), Some(b)) =>
              a.bounds != b.bounds || a.z_index != b.z_index
            };
          {...state, hover_changed: state.hover_changed || did_change};

        | `MouseDown(x, y, _, _) as click_evt =>
          switch (find_hover(~x, ~y)) {
          | Some({focus_key: fk, _}) when !Focus.is_empty(fk) =>
            let _ = set_focus_in_root(active.focus_list, fk);
            let msgs = dispatch_event(click_evt);
            {...state, focus_changed: Some(fk), messages: msgs @ state.messages};
          | _ => state
          }

        | `KeyDown('\t', []) =>
          next_focus_in_root(active.focus_list);
          {...state, focus_changed: Some(active.focus_list.selected_key)};

        | `KeyDown('\t', [`Shift]) =>
          prev_focus_in_root(active.focus_list);
          {...state, focus_changed: Some(active.focus_list.selected_key)};

        | _ when Event.is_component_relevant(event) =>
          let msgs = dispatch_event(event);
          {...state, messages: msgs @ state.messages};

        | _ => state
        };
      };

    List.fold_left(
      process_single_event,
      {exit: false, focus_changed: None, hover_changed: false, messages: []},
      events,
    )
    |> state_to_result;
  };
};
