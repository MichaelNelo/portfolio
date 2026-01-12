// Xterm.js bindings for js_of_ocaml
open Js_of_ocaml;

// Abstract types as Js.t objects

class type disposable_t = {
  pub dispose: unit => Js.meth(unit);
};
type disposable = Js.t(disposable_t);

class type key_event_t = {
  pub key: Js.readonly_prop(Js.t(Js.js_string));
  pub domEvent: Js.readonly_prop(Js.t(Dom_html.keyboardEvent));
};
type key_event = Js.t(key_event_t);

class type resize_event_t = {
  pub cols: Js.readonly_prop(Js.number_t);
  pub rows: Js.readonly_prop(Js.number_t);
};
type resize_event = Js.t(resize_event_t);

class type fit_addon_t = {
  pub fit: unit => Js.meth(unit);
};
type fit_addon = Js.t(fit_addon_t);

class type terminal_t = {
  pub cols: Js.readonly_prop(Js.number_t);
  pub rows: Js.readonly_prop(Js.number_t);
  pub onData:
    Js.meth_callback('any, Js.t(Js.js_string) => unit) =>
    Js.meth(disposable);
  pub onKey: Js.meth_callback('any, key_event => unit) => Js.meth(disposable);
  pub onResize:
    Js.meth_callback('any, resize_event => unit) => Js.meth(disposable);
  pub write: Js.t(Js.js_string) => Js.meth(unit);
  pub open_: Js.t(Dom_html.element) => Js.meth(unit);
  pub loadAddon: Js.t('a) => Js.meth(unit);
};
type terminal = Js.t(terminal_t);

// Disposable
let dispose = (d: disposable) => d##dispose();

// Terminal properties
let cols = (term: terminal): int =>
  term##.cols |> Js.to_int32 |> Int32.to_int;
let rows = (term: terminal): int =>
  term##.rows |> Js.to_int32 |> Int32.to_int;

// Terminal methods
let write = (term: terminal, text: string) => term##write(Js.string(text));

let on_data = (term: terminal, cb: string => unit): disposable =>
  term##onData(Js.wrap_callback(s => cb(Js.to_string(s))));

let on_key = (term: terminal, cb: key_event => unit): disposable =>
  term##onKey(Js.wrap_callback(cb));

let on_resize = (term: terminal, cb: resize_event => unit): disposable =>
  term##onResize(Js.wrap_callback(cb));

let open_terminal = (term: terminal, elem: Js.t(Dom_html.element)) =>
  term##open_(elem);

// Key event properties
let key_value = (evt: key_event) => Js.to_string(evt##.key);
let dom_event = (evt: key_event) => evt##.domEvent;

// Resize event properties
let resize_cols = (evt: resize_event): int =>
  evt##.cols |> Js.to_int32 |> Int32.to_int;
let resize_rows = (evt: resize_event): int =>
  evt##.rows |> Js.to_int32 |> Int32.to_int;

// FitAddon
let fit = (addon: fit_addon) => addon##fit();
let loadAddon = (term: terminal, addon: fit_addon) => term##loadAddon(addon);

// Import xterm constructors via require (bundler will resolve)
let terminal_class: Js.t({..}) =
  Js.Unsafe.js_expr({|require("@xterm/xterm").Terminal|});

let fit_addon_class: Js.t({..}) =
  Js.Unsafe.js_expr({|require("@xterm/addon-fit").FitAddon|});

let create_terminal = (): terminal =>
  Js.Unsafe.new_obj(terminal_class, [||]);

let create_fit_addon = (): fit_addon =>
  Js.Unsafe.new_obj(fit_addon_class, [||]);

// DOM access
let get_terminal_element = () => Dom_html.getElementById_exn("terminal");

let get_screen_element = () =>
  switch (
    Dom_html.document##querySelector(Js.string(".xterm-screen"))
    |> Js.Opt.to_option
  ) {
  | Some(el) => el
  | None => get_terminal_element()
  };

let initialize = () => {
  let term = create_terminal();
  let fit_addon = create_fit_addon();
  let terminal_dom = get_terminal_element();

  loadAddon(term, fit_addon);
  open_terminal(term, terminal_dom);
  fit(fit_addon);

  // Listen to window resize and call fit() to trigger terminal resize
  let _ =
    Dom_html.addEventListener(
      Dom_html.window,
      Dom_html.Event.resize,
      Dom_html.handler(_ => {
        fit(fit_addon);
        Js._true;
      }),
      Js._false,
    );

  term;
};

let size = term => (cols(term), rows(term));

// Event listener helpers with disposable pattern
let on_data = (~sw, terminal, cb) => {
  let d = on_data(terminal, cb);
  Eio.Switch.on_release(sw, () => dispose(d));
  d;
};

let on_key = (~sw, terminal, cb) => {
  let d = on_key(terminal, cb);
  Eio.Switch.on_release(sw, () => dispose(d));
  d;
};

let on_resize = (~sw, terminal, cb) => {
  let d = on_resize(terminal, cb);
  Eio.Switch.on_release(sw, () => dispose(d));
  d;
};

// Mouse event helpers
type mouse_disposable = {remove: unit => unit};

let on_mouse_event = (event_type: string, cb) => {
  let element = get_terminal_element();
  let handler =
    Dom_html.handler(evt => {
      cb(evt);
      Js._true;
    });
  let event_name = Dom_html.Event.make(event_type);
  let id = Dom_html.addEventListener(element, event_name, handler, Js._false);

  { remove: () => Dom_html.removeEventListener(id) };
};

let on_mousedown = (~sw, cb) => {
  let d = on_mouse_event("mousedown", cb);
  Eio.Switch.on_release(sw, d.remove);
  d;
};

let on_mouseup = (~sw, cb) => {
  let d = on_mouse_event("mouseup", cb);
  Eio.Switch.on_release(sw, d.remove);
  d;
};

let on_mousemove = (~sw, cb) => {
  let d = on_mouse_event("mousemove", cb);
  Eio.Switch.on_release(sw, d.remove);
  d;
};

// Get cell size for coordinate conversion
let get_cell_size = (term: terminal): (float, float) => {
  let element = get_screen_element();
  let rect = element##getBoundingClientRect;
  let (term_cols, term_rows) = size(term);
  let cell_width =
    Js.float_of_number(rect##.width) /. float_of_int(term_cols);
  let cell_height =
    Js.float_of_number(rect##.height) /. float_of_int(term_rows);
  (cell_width, cell_height);
};

// Convert pixel coordinates to cell coordinates
let pixel_to_cell = (term: terminal, px: int, py: int): (int, int) => {
  let element = get_screen_element();
  let rect = element##getBoundingClientRect;
  let (cell_width, cell_height) = get_cell_size(term);
  let rel_x = float_of_int(px) -. Js.float_of_number(rect##.left);
  let rel_y = float_of_int(py) -. Js.float_of_number(rect##.top);
  let col = int_of_float(Float.floor(rel_x /. cell_width));
  let row = int_of_float(Float.floor(rel_y /. cell_height));
  (col, row);
};
