# Creating Custom Components

Components in lib_ui follow a capability-based pattern where you declare what features a component needs (focus, hover, keyboard events, mouse events) and the framework handles registration automatically.

## Basic Component Structure

```reason
open Lib_ui;

let make = (~label, ~attr, ()) => {
  Component.make(
    ~caps=Component.empty,  // No capabilities needed
    ~render=_info => Notty.I.string(attr, label),
  );
};
```

## Capabilities System

Components declare capabilities using the `caps` parameter:

| Capability | Purpose | Provides in `view_info` |
|------------|---------|-------------------------|
| `Component.empty` | No interaction | Nothing |
| `Component.focus(key)` | Focusable | `focused: bool` |
| `Component.hover` | Hover detection | `hovered: bool` |
| `Component.on_keyboard(handler)` | Keyboard events | `focused: bool` |
| `Component.on_mouse(handler)` | Mouse events | `hovered: bool` |

Combine capabilities with `|||`:

```reason
let caps = Component.focus(focus_key) ||| Component.on_keyboard(handle_key);
```

## Interactive Component Example

Here's a button with focus, hover, and click handling:

```reason
open Lib_ui;

let make = (~label, ~attr, ~focused_attr, ~hover_attr, ~on_press, ~focus_priority=0, ()) => {
  let focus_key = Focus.make(~priority=focus_priority, ());

  let handle_keyboard = (event: Event.key_event) =>
    switch (event) {
    | `KeyDown(('\n' | ' '), _mods) => [on_press()]
    | _ => []
    };

  let handle_mouse = (event: Event.mouse_event) =>
    switch (event) {
    | `MouseDown(_) => [on_press()]
    | _ => []
    };

  let caps =
    Component.focus(focus_key)
    ||| Component.on_keyboard(handle_keyboard)
    ||| Component.on_mouse(handle_mouse);

  Component.make(
    ~caps,
    ~render=info => {
      let actual_attr =
        if (Component.focused(info)) { focused_attr }
        else if (Component.hovered(info)) { hover_attr }
        else { attr };
      Notty.I.string(actual_attr, label);
    },
  );
};
```

## Container Components

For components that contain other components, use `Component.container`:

```reason
let panel = (~title, ~children) => {
  Component.container(ctx => {
    let title_img = Notty.I.string(Notty.A.bold, title);
    let children_img = Component.render(children, ctx);
    Notty.I.vcat([title_img, children_img]);
  });
};
```

## Layout Combinators

Combine components using built-in layouts:

```reason
// Vertical stack
Component.vcat([component1, component2, component3])

// Horizontal stack
Component.hcat([left, middle, right])

// Z-layer stack (for overlays)
Component.zcat([background, foreground])

// Padding
Component.pad(~left=2, ~top=1, component)

// Cropping
Component.crop(~right=10, component)

// Message mapping
Component.map(child_component, child_msg => ParentMsg(child_msg))
```

## Focus Priority

When multiple components are focusable, priority determines initial focus:

```reason
// Higher priority = focused first on initial render
let save_button = Button.make(~focus_priority=1, ...);   // Focused first
let cancel_button = Button.make(~focus_priority=2, ...); // Second in tab order
```

Focus navigation:
- **Tab**: Next focusable component
- **Shift+Tab**: Previous focusable component

## Component Type Signature

```reason
type t('msg) = {render_with_ctx: Render.ctx('msg) => Notty.I.t};
```

Components are functions from render context to Notty images. The context carries:
- Terminal dimensions
- Current focus state
- Mouse position for hover detection
- Event handler registration
