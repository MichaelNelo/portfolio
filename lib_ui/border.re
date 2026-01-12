type style = {
  tl: string, // top-left
  tr: string, // top-right
  bl: string, // bottom-left
  br: string, // bottom-right
  h: string,  // horizontal
  v: string,  // vertical
};

let single: style = {
  tl: "┌",
  tr: "┐",
  bl: "└",
  br: "┘",
  h: "─",
  v: "│",
};

let double: style = {
  tl: "╔",
  tr: "╗",
  bl: "╚",
  br: "╝",
  h: "═",
  v: "║",
};

let rounded: style = {
  tl: "╭",
  tr: "╮",
  bl: "╰",
  br: "╯",
  h: "─",
  v: "│",
};

let bold: style = {
  tl: "┏",
  tr: "┓",
  bl: "┗",
  br: "┛",
  h: "━",
  v: "┃",
};

let make = (~style=single, ~attr=Notty.A.empty, child) =>
  Component.container(ctx => {
    let child_ctx = Render.Component.with_position(ctx, ~dx=1, ~dy=1, ());
    let inner = Component.render(child, child_ctx);
    let w = Notty.I.width(inner);
    let h = Notty.I.height(inner);

    let top =
      Notty.I.hcat([
        Notty.I.string(attr, style.tl),
        Notty.I.string(attr, String.concat("", List.init(w, _ => style.h))),
        Notty.I.string(attr, style.tr),
      ]);
    let bottom =
      Notty.I.hcat([
        Notty.I.string(attr, style.bl),
        Notty.I.string(attr, String.concat("", List.init(w, _ => style.h))),
        Notty.I.string(attr, style.br),
      ]);
    let left = Notty.I.vcat(List.init(h, _ => Notty.I.string(attr, style.v)));
    let right = Notty.I.vcat(List.init(h, _ => Notty.I.string(attr, style.v)));

    let middle = Notty.I.hcat([left, inner, right]);
    Notty.I.vcat([top, middle, bottom]);
  });
