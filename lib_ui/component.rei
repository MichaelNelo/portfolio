/** Restricted view info - phantom type controls field access */
type view_info('caps);

/** Only accessible when caps includes `Focused */
let focused: view_info([> `Focused]) => bool;

/** Only accessible when caps includes `Hovered */
let hovered: view_info([> `Hovered]) => bool;

/** Capability type with phantom row parameter */
type caps('msg, 'row);

/** Empty capabilities - closed row prevents accidental use with focused/hovered */
let empty: caps('msg, [`_NoCaps]);

/** Enables focused() accessor and keyboard event dispatch */
let focus: Focus.key => caps('msg, [> `Focused]);

/** Enables hovered() accessor and mouse event dispatch */
let hover: caps('msg, [> `Hovered]);

/** Register keyboard handler (requires focus capability) */
let on_keyboard: (Event.key_event => list('msg)) => caps('msg, [> `Focused]);

/** Register mouse handler (requires hover capability) */
let on_mouse: (Event.mouse_event => list('msg)) => caps('msg, [> `Hovered]);

/** Compose capabilities - rows unify via type inference */
let (|||): (caps('msg, 'row), caps('msg, 'row)) => caps('msg, 'row);

/** Component type - unified, no phantom types */
type t('msg);

/** Create leaf component from view_info-based render */
let make: (~render: view_info('caps) => Notty.I.t, ~caps: caps('msg, 'caps)) => t('msg);

/** Create container component that wraps children */
let container: (Render.ctx('msg) => Notty.I.t) => t('msg);

/** Render component to image */
let render: (t('msg), Render.ctx('msg)) => Notty.I.t;

/** Transform messages */
let map: (t('a), 'a => 'b) => t('b);

/** Vertical layout */
let vcat: list(t('msg)) => t('msg);

/** Horizontal layout */
let hcat: list(t('msg)) => t('msg);

/** Z-stack layout (overlay) */
let zcat: list(t('msg)) => t('msg);

/** Add padding around component */
let pad:
  (~left: int=?, ~top: int=?, ~right: int=?, ~bottom: int=?, t('msg)) => t('msg);

/** Crop component edges */
let crop:
  (~left: int=?, ~top: int=?, ~right: int=?, ~bottom: int=?, t('msg)) => t('msg);

/** Vertical alignment */
let vsnap: ([`Top | `Middle | `Bottom], t('msg)) => t('msg);

/** Horizontal alignment */
let hsnap: ([`Left | `Middle | `Right], t('msg)) => t('msg);
