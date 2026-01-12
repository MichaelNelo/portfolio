let make =
    (
      ~padding=0,
      ~padding_left=?,
      ~padding_top=?,
      ~padding_right=?,
      ~padding_bottom=?,
      ~bg=?,
      ~min_width=?,
      ~min_height=?,
      child,
    ) => {
  let pl = Option.value(padding_left, ~default=padding);
  let pt = Option.value(padding_top, ~default=padding);
  let pr = Option.value(padding_right, ~default=padding);
  let pb = Option.value(padding_bottom, ~default=padding);

  Component.container(ctx => {
    let child_ctx = Render.Component.with_position(ctx, ~dx=pl, ~dy=pt, ());
    let inner = Component.render(child, child_ctx);
    let padded = Notty.I.pad(~l=pl, ~t=pt, ~r=pr, ~b=pb, inner);

    let sized =
      switch (min_width, min_height) {
      | (Some(w), Some(h)) =>
        let curr_w = Notty.I.width(padded);
        let curr_h = Notty.I.height(padded);
        Notty.I.pad(~r=max(0, w - curr_w), ~b=max(0, h - curr_h), padded);
      | (Some(w), None) =>
        let curr_w = Notty.I.width(padded);
        Notty.I.pad(~r=max(0, w - curr_w), padded);
      | (None, Some(h)) =>
        let curr_h = Notty.I.height(padded);
        Notty.I.pad(~b=max(0, h - curr_h), padded);
      | (None, None) => padded
      };

    switch (bg) {
    | Some(color) =>
      let w = Notty.I.width(sized);
      let h = Notty.I.height(sized);
      let bg_fill = Notty.I.char(Notty.A.bg(color), ' ', w, h);
      Notty.I.zcat([bg_fill, sized]);
    | None => sized
    };
  });
};
