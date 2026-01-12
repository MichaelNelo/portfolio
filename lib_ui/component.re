type complete_view_info = {
  focused: bool,
  hovered: bool,
};

type view_info('caps) = {
  _focused: bool,
  _hovered: bool,
};

let focused: view_info([> `Focused]) => bool = info => info._focused;
let hovered: view_info([> `Hovered]) => bool = info => info._hovered;

let restrict = c => {_focused: c.focused, _hovered: c.hovered};

type caps_data('msg) = {
  focus_key: option(Focus.key),
  on_keyboard: option(Event.key_event => list('msg)),
  on_mouse: option(Event.mouse_event => list('msg)),
};

let empty_data = {focus_key: None, on_keyboard: None, on_mouse: None};

type caps('msg, 'row) =
  | Caps(caps_data('msg)): caps('msg, 'row);

let unwrap = (Caps(data)) => data;

let merge_data = (a, b) => {
  focus_key:
    switch (a.focus_key, b.focus_key) {
    | (Some(_) as k, _) => k
    | (_, Some(_) as k) => k
    | _ => None
    },
  on_keyboard:
    switch (a.on_keyboard, b.on_keyboard) {
    | (Some(_) as h, _) => h
    | (_, Some(_) as h) => h
    | _ => None
    },
  on_mouse:
    switch (a.on_mouse, b.on_mouse) {
    | (Some(_) as h, _) => h
    | (_, Some(_) as h) => h
    | _ => None
    },
};

let empty: caps(_, [`_NoCaps]) = Caps(empty_data);

let focus: Focus.key => caps(_, [> `Focused]) =
  key => Caps({...empty_data, focus_key: Some(key)});

let hover: caps(_, [> `Hovered]) = Caps(empty_data);

let on_keyboard: (Event.key_event => list('msg)) => caps('msg, [> `Focused]) =
  handler => Caps({...empty_data, on_keyboard: Some(handler)});

let on_mouse: (Event.mouse_event => list('msg)) => caps('msg, [> `Hovered]) =
  handler => Caps({...empty_data, on_mouse: Some(handler)});

let (|||): (caps('msg, 'row), caps('msg, 'row)) => caps('msg, 'row) =
  (Caps(a), Caps(b)) => Caps(merge_data(a, b));

type t('msg) = {render_with_ctx: Render.ctx('msg) => Notty.I.t};

let make_view_info = (ctx, caps) => {
  focused:
    switch (caps.focus_key) {
    | Some(key) => Render.Component.is_focused(ctx, key)
    | None => false
    },
  hovered: false,
};

// Dispatches Event.t to appropriate typed handlers
let make_event_handler = (on_keyboard_opt, on_mouse_opt, event) => {
  let keyboard_msgs =
    switch (on_keyboard_opt) {
    | Some(handler) =>
      switch (Event.as_key_event(event)) {
      | Some(key_ev) => handler(key_ev)
      | None => []
      }
    | None => []
    };
  let mouse_msgs =
    switch (on_mouse_opt) {
    | Some(handler) =>
      switch (Event.as_mouse_event(event)) {
      | Some(mouse_ev) => handler(mouse_ev)
      | None => []
      }
    | None => []
    };
  keyboard_msgs @ mouse_msgs;
};

// Registers focus handlers and interactive regions based on caps
let register_component = (ctx, caps, image) => {
  let w = Notty.I.width(image);
  let h = Notty.I.height(image);
  let (x, y) = Render.Component.get_offset(ctx);
  let z = Render.Component.get_z_index(ctx);
  let bounds = (x, y, w, h);

  switch (caps.focus_key) {
  | Some(focus_key) =>
    let handler = make_event_handler(caps.on_keyboard, caps.on_mouse);
    Render.Component.add_event_handler(focus_key, handler, ctx);
    Render.Component.register_hoverable(ctx, ~focus_key, ~bounds, ~z_index=z);
  | None =>
    switch (caps.on_mouse) {
    | Some(_) =>
      Render.Component.register_hoverable(
        ctx,
        ~focus_key=Focus.empty,
        ~bounds,
        ~z_index=z,
      );
    | None => ()
    }
  };
};

let make: type row. (~render: view_info(row) => Notty.I.t, ~caps: caps('msg, row)) => t('msg) =
    (~render, ~caps) => {
  let caps_data = unwrap(caps);

  {
    render_with_ctx: ctx => {
      let info = make_view_info(ctx, caps_data);
      let image = render(restrict(info));

      // Two-pass render: check actual hover after measuring image bounds
      let actual_hovered = Render.Component.check_hover(ctx, image);
      let image =
        if (actual_hovered != info.hovered) {
          render(restrict({...info, hovered: actual_hovered}));
        } else {
          image;
        };

      register_component(ctx, caps_data, image);
      Render.Component.invoke_on_render(ctx);
      image;
    },
  };
};

let container = render_fn => {render_with_ctx: render_fn};

let render = (component, ctx) => component.render_with_ctx(ctx);

let map = (component, f) => {
  render_with_ctx: ctx => {
    let mapped_ctx = Render.Component.cmap(ctx, f);
    component.render_with_ctx(mapped_ctx);
  },
};

let vcat = components => {
  render_with_ctx: ctx => {
    let (images, _) =
      List.fold_left(
        ((acc, y), child) => {
          let child_ctx = Render.Component.with_position(ctx, ~dy=y, ());
          let img = render(child, child_ctx);
          ([img, ...acc], y + Notty.I.height(img));
        },
        ([], 0),
        components,
      );
    Notty.I.vcat(List.rev(images));
  },
};

let hcat = components => {
  render_with_ctx: ctx => {
    let (images, _) =
      List.fold_left(
        ((acc, x), child) => {
          let child_ctx = Render.Component.with_position(ctx, ~dx=x, ());
          let img = render(child, child_ctx);
          ([img, ...acc], x + Notty.I.width(img));
        },
        ([], 0),
        components,
      );
    Notty.I.hcat(List.rev(images));
  },
};

let zcat = components => {
  render_with_ctx: ctx => {
    let (images, _) =
      List.fold_left(
        ((acc, z), child) => {
          let child_ctx = Render.Component.with_position(ctx, ~dz=z, ());
          let img = render(child, child_ctx);
          ([img, ...acc], z + 1);
        },
        ([], 0),
        components,
      );
    Notty.I.zcat(List.rev(images));
  },
};

let with_image_fn = (fn, component) => {
  render_with_ctx: ctx => fn(render(component, ctx)),
};

let pad = (~left=0, ~top=0, ~right=0, ~bottom=0, component) =>
  with_image_fn(
    Notty.I.pad(~l=left, ~t=top, ~r=right, ~b=bottom),
    component,
  );

let crop = (~left=0, ~top=0, ~right=0, ~bottom=0, component) =>
  with_image_fn(
    Notty.I.crop(~l=left, ~t=top, ~r=right, ~b=bottom),
    component,
  );

let with_dim_image_fn = (fn, dim, component) => {
  render_with_ctx: ctx => {
    let image = render(component, ctx);
    fn(dim(image), image);
  },
};

let vsnap = (align, component) =>
  with_dim_image_fn(Notty.I.vsnap(~align), Notty.I.height, component);

let hsnap = (align, component) =>
  with_dim_image_fn(Notty.I.hsnap(~align), Notty.I.width, component);
