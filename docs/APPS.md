# Building Applications with TEA

The App module provides the main loop for TUI applications using The Elm Architecture (TEA): Model-View-Update with Commands.

## Basic Application

```reason
open Lib_ui;

// 1. Define your state
type state = {
  count: int,
};

// 2. Define your messages
type msg =
  | Increment
  | Decrement
  | Quit;

// 3. Initial state
let init = {count: 0};

// 4. View function
let view = state =>
  Component.vcat([
    Text.make(Printf.sprintf("Count: %d", state.count), Notty.A.empty),
    Button.make(~label="[+]", ~on_press=() => Increment, ()),
    Button.make(~label="[-]", ~on_press=() => Decrement, ()),
    Button.make(~label="[Quit]", ~on_press=() => Quit, ()),
  ]);

// 5. Create App with driver
module MyApp = App.Sync.Make(Driver.Sync);

// 6. Update function (uses App's Cmd module)
let update = (state, msg) =>
  switch (msg) {
  | Increment => ({count: state.count + 1}, MyApp.Cmd.none)
  | Decrement => ({count: state.count - 1}, MyApp.Cmd.none)
  | Quit => MyApp.exit()
  };

// 7. Run
let () = MyApp.run(~init, ~view, ~update);
```

## App Variants

### Sync App (Domainslib)

For simple applications without async requirements:

```reason
module MyApp = App.Sync.Make(Driver.Sync);

// Commands run in parallel via Domainslib
let update = (state, msg) =>
  switch (msg) {
  | LoadData =>
    let cmd = MyApp.Cmd.make(() => {
      let data = fetch_data();  // Runs in separate domain
      DataLoaded(data)
    });
    (state, cmd)
  | _ => (state, MyApp.Cmd.none)
  };
```

### Eio App (Effects-based)

For async applications with fibers:

```reason
module MyApp = App.Eio.Make(EioDriver);

let update = (state, msg) =>
  switch (msg) {
  | LoadData =>
    let cmd = MyApp.Cmd.make((~sw) => {
      // Runs as Eio fiber
      Eio.Time.sleep(env#clock, 1.0);
      let data = fetch_data();
      DataLoaded(data)
    });
    ({...state, loading: true}, cmd)
  | _ => (state, MyApp.Cmd.none)
  };
```

## Commands

Commands represent side effects that produce messages:

```reason
// No effect
MyApp.Cmd.none

// Single command
MyApp.Cmd.make(() => SomeMsg)

// Batch multiple commands
MyApp.Cmd.batch([cmd1, cmd2, cmd3])
```

### Sync Commands

Execute in parallel using Domainslib. Results are queued and processed in the main loop.

### Eio Commands

Execute as fibers with access to the switch:

```reason
MyApp.Cmd.make((~sw) => {
  // Can fork sub-fibers
  Eio.Fiber.fork(~sw, () => background_task());
  ResultMsg
})
```

## Exiting the Application

Each App module provides an `exit` function:

```reason
| Quit => MyApp.exit()  // Type: unit => 'a (never returns)
```

- **Sync**: Calls `Stdlib.exit(0)`
- **Eio**: Raises internal exception caught by app loop, ensures cleanup

## Custom App Shell

To create a custom app shell, implement the main loop:

```reason
module CustomApp = (D: Driver.S) => {
  module Cmd = {
    type t('msg) = unit => 'msg;
    let none = () => ();
    let make = f => f;
    let batch = cmds => () => {
      List.iter(cmd => ignore(cmd()), cmds);
      // Return first result or implement custom logic
    };
  };

  let run = (~init, ~view, ~update) => {
    let driver = D.make();
    let rec loop = state => {
      // 1. Render
      let (w, h) = D.term_size(driver);
      Render.Frame.with_frame(~width=w, ~height=h, ~mouse_pos=None, frame => {
        let image = Render.Frame.draw(frame, ctx =>
          Component.render(view(state), ctx)
        );
        D.render(driver, image);

        // 2. Poll events
        let events = D.poll_events(driver);

        // 3. Process events and get messages
        let msgs = process_events(frame, events);

        // 4. Update state
        let (new_state, cmd) =
          List.fold_left(
            ((s, _), msg) => update(s, msg),
            (state, Cmd.none),
            msgs
          );

        // 5. Execute command
        let cmd_msg = cmd();

        // 6. Loop
        loop(new_state);
      });
    };
    loop(init);
  };
};
```

## Driver Requirements

Apps are parameterized by a Driver module:

```reason
module type S = {
  type t;
  let make: unit => t;
  let render: (t, Notty.I.t) => unit;
  let clear: t => unit;
  let poll_events: t => list(Event.t);
  let term_size: t => (int, int);
  let exit: t => unit;
};
```

See [DRIVERS.md](DRIVERS.md) for implementing custom drivers.
