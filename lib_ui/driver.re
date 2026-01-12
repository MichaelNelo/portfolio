module type S = {
  type t;

  let make: unit => t;
  let render: (t, Notty.I.t) => unit;
  let clear: t => unit;
  let poll_events: t => list(Event.t);
  let term_size: t => (int, int);
  let exit: t => unit;
};
