let render = (~text, ~attr) => _info => Notty.I.string(attr, text);

let make = (~text, ~attr=Notty.A.empty, ()) =>
  Component.make(~render=render(~text, ~attr), ~caps=Component.empty);
