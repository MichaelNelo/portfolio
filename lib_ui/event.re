type modifier = [
  | `Shift
  | `Alt
  | `Ctrl
];

type mouse_button = [
  | `Left
  | `Middle
  | `Right
];

// Keyboard events
type key_event = [
  | `KeyDown(char, list(modifier))
  | `KeyUp(char, list(modifier))
];

// Mouse events (coordinates relative to component region when dispatched)
type mouse_event = [
  | `MouseMove(int, int)
  | `MouseDown(int, int, mouse_button, list(modifier))
  | `MouseUp(int, int, mouse_button, list(modifier))
  | `MouseEnter
  | `MouseLeave
];

// Union of all events
type t = [
  key_event
  | mouse_event
  | `WinResize(int, int)
];

let is_focus_control =
  fun
  | `KeyDown('\t', []) => true
  | `KeyDown('\t', [`Shift]) => true
  | _ => false;

let is_exit_control =
  fun
  | `KeyDown('\027', []) => true
  | `KeyDown('\003', []) => true
  | _ => false;

let is_component_relevant = evt =>
  !is_focus_control(evt) && !is_exit_control(evt);

let is_mouse_move =
  fun
  | `MouseMove(_, _) => true
  | _ => false;

let is_mouse_click =
  fun
  | `MouseDown(_, _, _, _) => true
  | `MouseUp(_, _, _, _) => true
  | _ => false;

let is_key_event =
  fun
  | `KeyDown(_, _) => true
  | `KeyUp(_, _) => true
  | _ => false;

let is_mouse_event =
  fun
  | `MouseMove(_, _) => true
  | `MouseDown(_, _, _, _) => true
  | `MouseUp(_, _, _, _) => true
  | `MouseEnter => true
  | `MouseLeave => true
  | _ => false;

let get_mouse_pos =
  fun
  | `MouseMove(x, y) => Some((x, y))
  | `MouseDown(x, y, _, _) => Some((x, y))
  | `MouseUp(x, y, _, _) => Some((x, y))
  | _ => None;

let as_key_event =
  fun
  | `KeyDown(_, _) as e => Some(e)
  | `KeyUp(_, _) as e => Some(e)
  | _ => None;

let as_mouse_event =
  fun
  | `MouseMove(_, _) as e => Some(e)
  | `MouseDown(_, _, _, _) as e => Some(e)
  | `MouseUp(_, _, _, _) as e => Some(e)
  | `MouseEnter as e => Some(e)
  | `MouseLeave as e => Some(e)
  | _ => None;
