open Tui;
open Tui.Style;

type msg =
  | UsernameChanged(Input.state)
  | PasswordChanged(Input.state)
  | Submit
  | Clear
  | Quit;

type state = {
  username: Input.state,
  password: Input.state,
  status: string,
  submitted_count: int,
};

let init: state = {
  username: Input.empty,
  password: Input.empty,
  status: "Enter username and password. Tab to switch focus.",
  submitted_count: 0,
};

let view = (state: state): Component.t(msg) => {
  let title = Text.make(~text="=== Sync Demo ===", ~attr=fg(cyan) ||| st(bold), ());

  let status_line = Text.make(~text=state.status, ~attr=fg(yellow), ());

  let username_label = Text.make(~text="Username: ", ());
  let username_input =
    Input.make(
      ~state=state.username,
      ~focus_priority=1,
      ~placeholder="enter username",
      ~on_change=s => UsernameChanged(s),
      (),
    );
  let username_row = Component.hcat([username_label, username_input]);

  let password_label = Text.make(~text="Password: ", ());
  let password_input =
    Input.make(
      ~state=state.password,
      ~focus_priority=2,
      ~placeholder="enter password",
      ~on_change=s => PasswordChanged(s),
      (),
    );
  let password_row = Component.hcat([password_label, password_input]);

  let submit_btn =
    Button.make(
      ~label="[Submit]",
      ~focus_priority=3,
      ~attr=fg(green),
      ~hover_attr=fg(black) ||| bg(green),
      ~focused_attr=fg(black) ||| bg(green),
      ~on_press=() => Submit,
      (),
    );

  let clear_btn =
    Button.make(
      ~label="[Clear]",
      ~focus_priority=4,
      ~attr=fg(red),
      ~hover_attr=fg(black) ||| bg(red),
      ~focused_attr=fg(black) ||| bg(red),
      ~on_press=() => Clear,
      (),
    );

  let quit_btn =
    Button.make(
      ~label="[Quit]",
      ~focus_priority=5,
      ~attr=fg(white),
      ~hover_attr=fg(black) ||| bg(white),
      ~focused_attr=fg(black) ||| bg(white),
      ~on_press=() => Quit,
      (),
    );

  let spacer = Text.make(~text="  ", ());
  let button_row = Component.hcat([submit_btn, spacer, clear_btn, spacer, quit_btn]);

  let counter =
    Text.make(
      ~text=Printf.sprintf("Submitted: %d times", state.submitted_count),
      ~attr=fg(cyan),
      (),
    );

  let help =
    Text.make(
      ~text="Tab: next | Shift+Tab: prev | Enter/Space: activate | Mouse: hover",
      ~attr=fg(white),
      (),
    );

  Border.make(
    ~style=Border.rounded,
    ~attr=fg(white),
    Box.make(
      ~padding=1,
      Component.vcat([
        title,
        Text.make(~text="", ()),
        status_line,
        Text.make(~text="", ()),
        username_row,
        password_row,
        Text.make(~text="", ()),
        button_row,
        Text.make(~text="", ()),
        counter,
        Text.make(~text="", ()),
        help,
      ]),
    ),
  );
};

let update = (state: state, msg: msg): (state, Tui_unix.App.Cmd.t(msg)) => {
  let state' =
    switch (msg) {
    | UsernameChanged(username) => {...state, username, status: "Editing username..."}
    | PasswordChanged(password) => {...state, password, status: "Editing password..."}
    | Submit =>
      if (state.username.value == "" || state.password.value == "") {
        {...state, status: "Error: Both fields are required!"};
      } else {
        {
          ...state,
          status:
            Printf.sprintf(
              "Submitted! User: %s, Pass: %s",
              state.username.value,
              String.make(String.length(state.password.value), '*'),
            ),
          submitted_count: state.submitted_count + 1,
        };
      }
    | Clear => {
        ...state,
        username: Input.empty,
        password: Input.empty,
        status: "Form cleared.",
      }
    | Quit => Tui_unix.App.exit()
    };
  (state', Tui_unix.App.Cmd.none);
};

let () = Tui_unix.App.run(~init, ~view, ~update);
