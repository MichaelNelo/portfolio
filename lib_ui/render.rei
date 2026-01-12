type hoverable_region = {
  bounds: (int, int, int, int),
  z_index: int,
  focus_key: Focus.key,
};

type interaction_snapshot = {
  hoverables: list(hoverable_region),
  mouse_pos: option((int, int)),
};

type root_ctx('msg);
type ctx('msg);

/** API for component authors */
module Component: {
  type view_info = {
    attributes: Notty.A.t,
    width: int,
    height: int,
    focused: bool,
    hovered: bool,
  };

  let of_root: root_ctx('msg) => ctx('msg);
  let make_view_info: (ctx('msg), Focus.key) => view_info;

  /** Check if focus_key is currently focused */
  let is_focused: (ctx('msg), Focus.key) => bool;

  /** Check hover using actual rendered image dimensions */
  let check_hover: (ctx('msg), Notty.I.t) => bool;

  /** Get current accumulated offset */
  let get_offset: ctx('msg) => (int, int);

  /** Get current accumulated z-index */
  let get_z_index: ctx('msg) => int;

  /** Register a focus node (adds to focus list) */
  let register_focus: (ctx('msg), Focus.key) => unit;

  /** Add event handler for a focus key */
  let add_event_handler: (Focus.key, Event.t => list('msg), ctx('msg)) => unit;

  /** Register hoverable region */
  let register_hoverable:
    (ctx('msg), ~focus_key: Focus.key, ~bounds: (int, int, int, int), ~z_index: int) => unit;

  /** Register focus handler and hoverable region for a component */
  let register_interactive:
    (
      ctx('msg),
      ~focus_key: Focus.key,
      ~image: Notty.I.t,
      Event.t => list('msg)
    ) =>
    unit;

  let with_position:
    (ctx('msg), ~dx: int=?, ~dy: int=?, ~dz: int=?, unit) => ctx('msg);
  let cmap: (ctx('pmsg), 'cmsg => 'pmsg) => ctx('cmsg);

  /** Yield point for Eio interruptible rendering */
  let invoke_on_render: ctx(_) => unit;
};

/** API for the App loop */
module Frame: {
  type active('msg);

  type result = {
    focus: Focus.key,
    hover: option(hoverable_region),
  };

  let with_frame:
    (
      ~width: int,
      ~height: int,
      ~focus: Focus.selector=?,
      ~mouse_pos: option((int, int))=?,
      ~on_render: unit => unit=?,
      active('msg) => 'a
    ) =>
    'a;

  let draw:
    (active('msg), ~prev_focus: Focus.key=?, ctx('msg) => Notty.I.t) => Notty.I.t;

  let result: active('msg) => result;
  let snapshot: active('msg) => interaction_snapshot;
  let find_topmost_hover: active(_) => option(hoverable_region);
  let get_hoverable_regions: active(_) => list(hoverable_region);

  type poll_result('msg) = [
    | `Exit
    | `FocusChanged(Focus.key, list('msg))
    | `HoverChanged(list('msg))
    | `Messages(list('msg))
  ];

  /** Use `External for cached hoverables in concurrent scenarios (Eio) */
  type hover_source = [
    | `Frame
    | `External(list(hoverable_region))
  ];

  /** Process raw events into classified poll results.
    Returns None when no action needed (continue polling). */
  let process_events:
    (
      active('msg),
      ~prev_hover: option(hoverable_region),
      ~hover_source: hover_source=?,
      list(Event.t)
    ) =>
    option(poll_result('msg));
};
