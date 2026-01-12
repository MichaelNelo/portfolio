type state = {
  value: string,
  cursor: int,
};

let empty = {value: "", cursor: 0};

let of_string = value => {value, cursor: String.length(value)};

let caps = (~focus_priority, ~state, ~on_change, ~on_submit) => {
  open Component;
  let key = Focus.of_int(focus_priority);

  let handle_keyboard = ev =>
    switch (ev) {
    | `KeyDown('\n', _) =>
      switch (on_submit) {
      | Some(f) => [f(state.value)]
      | None => []
      }

    | `KeyDown('\b', _) when state.cursor > 0 =>
      let before = String.sub(state.value, 0, state.cursor - 1);
      let after =
        String.sub(state.value, state.cursor, String.length(state.value) - state.cursor);
      [on_change({value: before ++ after, cursor: state.cursor - 1})]

    | `KeyDown('H', [`Ctrl]) when state.cursor > 0 =>
      [on_change({...state, cursor: state.cursor - 1})]

    | `KeyDown('L', [`Ctrl]) when state.cursor < String.length(state.value) =>
      [on_change({...state, cursor: state.cursor + 1})]

    | `KeyDown(c, _) when c >= ' ' && c <= '~' =>
      let before = String.sub(state.value, 0, state.cursor);
      let after =
        String.sub(state.value, state.cursor, String.length(state.value) - state.cursor);
      [on_change({value: before ++ String.make(1, c) ++ after, cursor: state.cursor + 1})]

    | _ => []
    };

  focus(key) ||| on_keyboard(handle_keyboard);
};

let render = (~state, ~attr, ~cursor_attr, ~placeholder) => info => {
  let text = state.value == "" ? placeholder : state.value;
  let len = String.length(text);

  if (!Component.focused(info)) {
    Notty.I.string(attr, len == 0 ? " " : text);
  } else if (len == 0) {
    Notty.I.string(cursor_attr, " ");
  } else if (state.cursor >= len) {
    Notty.I.hcat([Notty.I.string(attr, text), Notty.I.string(cursor_attr, " ")]);
  } else {
    let before = String.sub(text, 0, state.cursor);
    let at_cursor = String.sub(text, state.cursor, 1);
    let after = String.sub(text, state.cursor + 1, len - state.cursor - 1);
    Notty.I.hcat([
      Notty.I.string(attr, before),
      Notty.I.string(cursor_attr, at_cursor),
      Notty.I.string(attr, after),
    ]);
  };
};

let make =
    (
      ~state=empty,
      ~focus_priority=0,
      ~attr=Notty.A.empty,
      ~cursor_attr=Notty.A.(st(reverse)),
      ~placeholder="",
      ~on_change,
      ~on_submit=?,
      (),
    ) =>
  Component.make(
    ~render=render(~state, ~attr, ~cursor_attr, ~placeholder),
    ~caps=caps(~focus_priority, ~state, ~on_change, ~on_submit),
  );
