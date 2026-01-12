open Tui;
open Tui.Style;

type msg =
  | Increment
  | Decrement
  | Reset
  | SetStep(Input.state)
  | Quit;

type state = {
  count: int,
  step_input: Input.state,
  step: int,
  history: list(int),
};

let init: state = {
  count: 0,
  step_input: Input.of_string("1"),
  step: 1,
  history: [0],
};

let view = (state: state): Component.t(msg) => {
  let title = Text.make(~text="=== Eio Demo: Counter ===", ~attr=fg(magenta) ||| st(bold), ());

  let count_display =
    Text.make(
      ~text=Printf.sprintf("Count: %d", state.count),
      ~attr=fg(if (state.count >= 0) { green } else { red }) ||| st(bold),
      (),
    );

  let step_label = Text.make(~text="Step: ", ());
  let step_input =
    Input.make(~state=state.step_input, ~focus_priority=1, ~placeholder="1", ~on_change=s =>
      SetStep(s)
    , ());
  let step_row = Component.hcat([step_label, step_input]);

  let inc_btn =
    Button.make(
      ~label="[+]",
      ~focus_priority=2,
      ~attr=fg(green),
      ~focused_attr=fg(black) ||| bg(green),
      ~hover_attr=fg(black) ||| bg(green),
      ~on_press=() => Increment,
      (),
    );

  let dec_btn =
    Button.make(
      ~label="[-]",
      ~focus_priority=3,
      ~attr=fg(red),
      ~focused_attr=fg(black) ||| bg(red),
      ~hover_attr=fg(black) ||| bg(red),
      ~on_press=() => Decrement,
      (),
    );

  let reset_btn =
    Button.make(
      ~label="[Reset]",
      ~focus_priority=4,
      ~attr=fg(yellow),
      ~focused_attr=fg(black) ||| bg(yellow),
      ~hover_attr=fg(black) ||| bg(yellow),
      ~on_press=() => Reset,
      (),
    );

  let quit_btn =
    Button.make(
      ~label="[Quit]",
      ~focus_priority=5,
      ~attr=fg(white),
      ~focused_attr=fg(black) ||| bg(white),
      ~hover_attr=fg(black) ||| bg(white),
      ~on_press=() => Quit,
      (),
    );

  let spacer = Text.make(~text=" ", ());
  let button_row =
    Component.hcat([inc_btn, spacer, dec_btn, spacer, reset_btn, spacer, quit_btn]);

  let history_str =
    state.history |> List.rev |> List.map(string_of_int) |> String.concat(" -> ");
  let history_line = Text.make(~text="History: " ++ history_str, ~attr=fg(cyan), ());

  let current_step =
    Text.make(~text=Printf.sprintf("Current step value: %d", state.step), ~attr=fg(white), ());

  let help =
    Text.make(
      ~text="Tab: next | Shift+Tab: prev | Enter/Space: activate | h/l: cursor",
      ~attr=fg(white),
      (),
    );

  Border.make(
    ~style=Border.double,
    ~attr=fg(magenta),
    Box.make(
      ~padding=1,
      Component.vcat([
        title,
        Text.make(~text="", ()),
        count_display,
        Text.make(~text="", ()),
        step_row,
        current_step,
        Text.make(~text="", ()),
        button_row,
        Text.make(~text="", ()),
        history_line,
        Text.make(~text="", ()),
        help,
      ]),
    ),
  );
};

let subscriptions = (_state, _stream) => ();

let () = {
  Eio_main.run(env => {
    module Config = {
      type stdin_ty = Eio_unix.source_ty;
      type stdout_ty = Eio_unix.sink_ty;
      let stdin = Eio.Stdenv.stdin(env);
      let stdout = Eio.Stdenv.stdout(env);
    };
    module EioDriver = Tui_eio_unix.Driver.Make(Config);
    module EioApp = Tui_eio.App.Make(EioDriver);

    let clock = env#clock;

    let update = (state: state, msg: msg): (state, EioApp.Cmd.t(msg)) => {
      let (state', cmd) =
        switch (msg) {
        | Increment =>
          let new_count = state.count + state.step;
          (
            {...state, count: new_count, history: [new_count, ...state.history]},
            Some(
              EioApp.Cmd.make((~sw) => {
                let _ = sw;
                Eio.Time.sleep(clock, 1.0);
                SetStep(Input.of_string(string_of_int(state.step + 2)));
              }),
            ),
          );
        | Decrement =>
          let new_count = state.count - state.step;
          ({...state, count: new_count, history: [new_count, ...state.history]}, None);
        | Reset => ({...state, count: 0, history: [0, ...state.history]}, None)
        | SetStep(step_input) =>
          let step =
            switch (int_of_string_opt(step_input.value)) {
            | Some(n) when n > 0 => n
            | _ => state.step
            };
          ({...state, step_input, step}, None);
        | Quit => EioApp.exit()
        };

      (state', Option.value(cmd, ~default=EioApp.Cmd.none));
    };

    EioApp.run(~init, ~view, ~subscriptions, ~update);
  });
};
