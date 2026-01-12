# Implementing Custom Drivers

Drivers abstract the platform-specific details of terminal rendering and event handling. This allows the same application code to run on different platforms.

## Driver Interface

```reason
module type S = {
  type t;

  /** Create a new driver instance */
  let make: unit => t;

  /** Render a Notty image to the terminal */
  let render: (t, Notty.I.t) => unit;

  /** Clear the terminal screen */
  let clear: t => unit;

  /** Poll for input events (blocking) */
  let poll_events: t => list(Event.t);

  /** Get terminal dimensions (width, height) */
  let term_size: t => (int, int);

  /** Clean up and exit */
  let exit: t => unit;
};
```

## Event Types

Drivers must translate platform events to `Event.t`:

```reason
type modifier = [ `Shift | `Alt | `Ctrl ];
type mouse_button = [ `Left | `Middle | `Right ];

type t = [
  | `WinResize(int, int)           // (width, height)
  | `MouseMove(int, int)           // (x, y) in cells
  | `MouseDown(int, int, mouse_button, list(modifier))
  | `MouseUp(int, int, mouse_button, list(modifier))
  | `KeyDown(char, list(modifier))
];
```

## Example: Unix Terminal Driver

Using Notty for native terminal rendering:

```reason
module UnixDriver: Driver.S = {
  type t = {
    term: Notty_unix.Term.t,
    mutable size: (int, int),
  };

  let make = () => {
    let term = Notty_unix.Term.create();
    let size = Notty_unix.Term.size(term);
    {term, size};
  };

  let render = (t, image) => {
    Notty_unix.Term.image(t.term, image);
  };

  let clear = t => {
    Notty_unix.Term.image(t.term, Notty.I.empty);
  };

  let poll_events = t => {
    switch (Notty_unix.Term.event(t.term)) {
    | `Key(`Enter, mods) => [`KeyDown('\n', parse_mods(mods))]
    | `Key(`Escape, mods) => [`KeyDown('\027', parse_mods(mods))]
    | `Key(`ASCII(c), mods) => [`KeyDown(c, parse_mods(mods))]
    | `Mouse((`Press(btn), (x, y), mods)) =>
      [`MouseDown(x, y, parse_button(btn), parse_mods(mods))]
    | `Mouse((`Release, (x, y), mods)) =>
      [`MouseUp(x, y, `Left, parse_mods(mods))]
    | `Resize(w, h) =>
      t.size = (w, h);
      [`WinResize(w, h)]
    | _ => []
    };
  };

  let term_size = t => t.size;

  let exit = t => {
    Notty_unix.Term.release(t.term);
  };
};
```

## Example: Browser Driver (xterm.js)

Using js_of_ocaml and xterm.js:

```reason
module BrowserDriver: Driver.S = {
  type t = {
    term: Xterm.terminal,
    machine: Notty.Tmachine.t,
    buf: Buffer.t,
  };

  let make = () => {
    let term = Xterm.initialize();
    let machine = Notty.Tmachine.create(
      ~mouse=false,
      ~bpaste=false,
      Notty.Cap.ansi
    );
    let (w, h) = Xterm.size(term);
    Notty.Tmachine.set_size(machine, (w, h));
    {term, machine, buf: Buffer.create(4096)};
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

  let poll_events = t => {
    // Use Eio_js_backend.await for async event polling
    Eio_js_backend.await(
      ~cancel=Fun.const(),
      ~setup=(~resolve, ~reject as _) => {
        let _ = Xterm.on_key(~sw, t.term, evt => {
          let events = parse_key_event(evt);
          resolve(events);
        });
        ()
      }
    );
  };

  let term_size = t => Xterm.size(t.term);

  let exit = _ => ();
};
```

## Key Implementation Details

### Rendering with Notty.Tmachine

For non-Notty backends, use `Notty.Tmachine` to convert images to ANSI escape sequences:

```reason
let machine = Notty.Tmachine.create(~mouse=false, ~bpaste=false, Notty.Cap.ansi);

let render_to_string = image => {
  Notty.Tmachine.set_size(machine, (Notty.I.width(image), Notty.I.height(image)));
  Notty.Tmachine.image(machine, image);
  let buf = Buffer.create(1024);
  Notty.Tmachine.output(machine, buf);
  Buffer.contents(buf);
};
```

### Mouse Coordinate Translation

For browser drivers, convert pixel coordinates to cell coordinates:

```reason
let pixel_to_cell = (term, px, py) => {
  let (cell_w, cell_h) = get_cell_size(term);
  let col = int_of_float(float_of_int(px) /. cell_w);
  let row = int_of_float(float_of_int(py) /. cell_h);
  (col, row);
};
```

### Event Loop Considerations

- **Blocking**: Native drivers typically block on `poll_events`
- **Async**: Browser drivers use promises/callbacks via `Eio_js_backend`
- **Batching**: Return multiple events from a single poll when possible

## Registering with App

Pass your driver to the App functor:

```reason
module MyApp = App.Sync.Make(MyCustomDriver);
// or
module MyApp = App.Eio.Make(MyCustomDriver);
```

## Testing Drivers

Create a test driver that records events:

```reason
module TestDriver: Driver.S = {
  type t = {
    mutable events: list(Event.t),
    mutable rendered: list(Notty.I.t),
  };

  let make = () => {events: [], rendered: []};

  let render = (t, img) => t.rendered = [img, ...t.rendered];

  let inject_event = (t, evt) => t.events = [evt, ...t.events];

  let poll_events = t => {
    let evts = List.rev(t.events);
    t.events = [];
    evts;
  };

  // ... rest of interface
};
```
