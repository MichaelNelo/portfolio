type key =
  | FocusKey({priority: int});

let make = p => FocusKey({ priority: p });
let of_int = n => n < 0 ? FocusKey({ priority: (-1) }) : make(n);
let empty = FocusKey({ priority: (-1) });
let is_empty = (FocusKey({ priority })) => priority < 0;
let priority = (FocusKey({ priority })) => priority;
let eq = (FocusKey({ priority: a }), FocusKey({ priority: b })) => a == b;

type selector = key => bool;

let by_priority = (p, FocusKey({ priority })) => priority == p;
let by_key = (target, key) => eq(target, key);
let first = _ => true;
let matches = (sel, key) => sel(key);
