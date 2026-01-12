exception Exit_app;

module Make: (Tui.Driver.S) => {
    module Cmd: {
      type t('msg);

      let none: t(_);
      let make: ((~sw: Eio.Switch.t) => 'msg) => t('msg);
      let batch: list(t('msg)) => t('msg);
    };

    let exit: unit => 'a;

    let run:
      (
        ~init: 'state,
        ~view: 'state => Tui.Component.t('msg),
        ~subscriptions: ('state, Eio.Stream.t(list('msg))) => unit,
        ~update: ('state, 'msg) => ('state, Cmd.t('msg))
      ) =>
      unit;
  };
