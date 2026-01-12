let caps = (~focus_priority, ~on_press) => {
  open Component;
  let key = Focus.of_int(focus_priority);

  focus(key)
  ||| hover
  ||| on_keyboard(ev =>
        switch (ev) {
        | `KeyDown('\n', _)
        | `KeyDown(' ', _) => [on_press()]
        | _ => []
        }
      )
  ||| on_mouse(ev =>
        switch (ev) {
        | `MouseDown(_, _, `Left, _) => [on_press()]
        | _ => []
        }
      );
};

let render = (~label, ~attr, ~focused_attr, ~hover_attr) => info => {
  let actual_attr =
    if (Component.focused(info)) {
      focused_attr;
    } else if (Component.hovered(info)) {
      hover_attr;
    } else {
      attr;
    };
  Notty.I.string(actual_attr, label);
};

let make =
    (
      ~label,
      ~focus_priority=0,
      ~attr=Notty.A.empty,
      ~focused_attr=Notty.A.(st(reverse)),
      ~hover_attr=Notty.A.(st(underline)),
      ~on_press,
      (),
    ) =>
  Component.make(
    ~render=render(~label, ~attr, ~focused_attr, ~hover_attr),
    ~caps=caps(~focus_priority, ~on_press),
  );
