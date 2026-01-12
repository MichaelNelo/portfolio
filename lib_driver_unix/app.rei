module Cmd: {
  type t('msg);

  let none: t(_);
  let make: (unit => 'msg) => t('msg);
  let batch: list(t('msg)) => t('msg);
};

let exit: unit => 'a;

let run:
  (
    ~init: 'state,
    ~view: 'state => Tui.Component.t('msg),
    ~update: ('state, 'msg) => ('state, Cmd.t('msg))
  ) =>
  unit;
