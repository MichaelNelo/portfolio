// Driver for xterm.js with js_of_ocaml
open Js_of_ocaml;

type t = {
  term: Xterm.terminal,
  machine: Notty.Tmachine.t,
  buf: Buffer.t,
  mutable last_mouse_cell: option((int, int)),
};

let make = () => {
  let term = Xterm.initialize();
  let machine =
    Notty.Tmachine.create(~mouse=false, ~bpaste=false, Notty.Cap.ansi);
  let (w, h) = Xterm.size(term);
  Notty.Tmachine.set_size(machine, (w, h));
  {
    term,
    machine,
    buf: Buffer.create(4096),
    last_mouse_cell: None,
  };
};

let render = (t, image) => {
  let (w, h) = (Notty.I.width(image), Notty.I.height(image));
  Notty.Tmachine.set_size(t.machine, (w, h));
  Notty.Tmachine.image(t.machine, image);
  Buffer.clear(t.buf);
  Notty.Tmachine.output(t.machine, t.buf);
  Xterm.write(t.term, Buffer.contents(t.buf));
};

let clear = _ => ();

let parse_key_mods = evt => {
  let isShiftKey = Js.to_bool(evt##.shiftKey);
  let isCtrlKey = Js.to_bool(evt##.ctrlKey);
  let isAltKey = Js.to_bool(evt##.metaKey);

  []
  |> List.append(isShiftKey ? [`Shift] : [])
  |> List.append(isCtrlKey ? [`Ctrl] : [])
  |> List.append(isAltKey ? [`Alt] : []);
};

let parse_mouse_mods = evt => {
  let isShiftKey = Js.to_bool(evt##.shiftKey);
  let isCtrlKey = Js.to_bool(evt##.ctrlKey);
  let isAltKey = Js.to_bool(evt##.metaKey);

  []
  |> List.append(isShiftKey ? [`Shift] : [])
  |> List.append(isCtrlKey ? [`Ctrl] : [])
  |> List.append(isAltKey ? [`Alt] : []);
};

let parse_mouse_button = evt => {
  switch (evt##.button) {
  | 0 => `Left
  | 1 => `Middle
  | 2 => `Right
  | _ => `Left
  };
};

let poll_keyboard = term =>
  Eio.Switch.run(sw => {
    let event_of_string = mods =>
      Fun.compose(List.map(c => `KeyDown((c, mods)))) @@
      Fun.compose(List.of_seq) @@
      String.to_seq;

    Eio_js_backend.await(
      ~cancel=Fun.const(),
      ~setup=(~resolve, ~reject as _) => {
        let _ =
          Xterm.on_key(
            ~sw,
            term,
            evt => {
              let dom_evt = Xterm.dom_event(evt);
              let code =
                dom_evt##.code
                |> Js.Optdef.to_option
                |> Option.map(Js.to_string);
              let emit_keys = () => {
                let str = Xterm.key_value(evt);
                resolve(event_of_string(parse_key_mods(dom_evt), str));
              };
              let str = Xterm.key_value(evt);

              switch (code) {
              | None => emit_keys()
              | Some("Backspace") =>
                resolve([`KeyDown(('\b', parse_key_mods(dom_evt)))])
              | Some("Tab") =>
                resolve([`KeyDown(('\t', parse_key_mods(dom_evt)))])
              | Some("Space") =>
                resolve([`KeyDown((' ', parse_key_mods(dom_evt)))])
              | Some("Enter") =>
                resolve([`KeyDown(('\n', parse_key_mods(dom_evt)))])
              | Some("Escape") =>
                resolve([`KeyDown(('\027', parse_key_mods(dom_evt)))])
              | Some(k) =>
                if (String.ends_with(~suffix=String.uppercase_ascii(str), k)) {
                  emit_keys();
                }
              };
            },
          );
        ();
      },
    );
  });

let poll_resize = term =>
  Eio.Switch.run(sw => {
    Eio_js_backend.await(
      ~cancel=Fun.const(),
      ~setup=(~resolve, ~reject as _) => {
        let _ =
          Xterm.on_resize(
            ~sw,
            term,
            evt => {
              let cols = Xterm.resize_cols(evt);
              let rows = Xterm.resize_rows(evt);
              resolve([`WinResize((cols, rows))]);
            },
          );
        ();
      },
    )
  });

let poll_mouse = t =>
  Eio.Switch.run(sw => {
    Eio_js_backend.await(
      ~cancel=Fun.const(),
      ~setup=(~resolve, ~reject as _) => {
        let make_mouse_handler = (make_event, evt) => {
          let px = evt##.clientX;
          let py = evt##.clientY;
          let (x, y) = Xterm.pixel_to_cell(t.term, px, py);
          let mods = parse_mouse_mods(evt);
          let button = parse_mouse_button(evt);
          resolve([make_event(x, y, button, mods)]);
        };

        let mousedown_handler =
          make_mouse_handler((x, y, btn, mods) =>
            `MouseDown((x, y, btn, mods))
          );
        let mouseup_handler =
          make_mouse_handler((x, y, btn, mods) =>
            `MouseUp((x, y, btn, mods))
          );
        let mousemove_handler = evt => {
          let px = evt##.clientX;
          let py = evt##.clientY;
          let (x, y) = Xterm.pixel_to_cell(t.term, px, py);
          let cell_changed =
            switch (t.last_mouse_cell) {
            | None => true
            | Some((lx, ly)) => lx != x || ly != y
            };

          if (cell_changed) {
            t.last_mouse_cell = Some((x, y));
            resolve([`MouseMove((x, y))]);
          };
        };

        let _ = Xterm.on_mousedown(~sw, mousedown_handler);
        let _ = Xterm.on_mouseup(~sw, mouseup_handler);
        let _ = Xterm.on_mousemove(~sw, mousemove_handler);
        ();
      },
    )
  });

let poll_events = t =>
  Eio.Fiber.n_any([
    () => poll_keyboard(t.term),
    () => poll_resize(t.term),
    () => poll_mouse(t),
  ])
  |> List.concat;

let term_size = t => Xterm.size(t.term);

let exit = _ => ();
