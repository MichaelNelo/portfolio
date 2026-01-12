# Portfolio

A Terminal User Interface (TUI) portfolio that runs both in the browser and native terminal.

## Why a TUI Portfolio?

Traditional web portfolios are great for showcasing frontend skills, but they don't represent the daily workflow of backend and systems programmers. We spend our time in terminals, CLIs, and text-based interfaces—not flashy web UIs.

This portfolio is built as a TUI because:

- **Authentic representation**: It demonstrates the kind of interfaces backend developers actually build and use daily
- **Technical depth**: Building a cross-platform TUI framework requires understanding rendering pipelines, event systems, and platform abstraction—core systems programming concepts
- **Dual deployment**: The same Reason/OCaml code runs natively in your terminal and compiled to JavaScript in the browser via xterm.js

## Architecture

Built with an Elm-inspired architecture (TEA - The Elm Architecture):

```reason
type state = { ... };
type msg = | Action1 | Action2 | ...;

let init = { ... };
let view = state => Component.t(msg);
let update = (state, msg) => (state, Cmd.t(msg));
```

### Core Libraries

| Directory | Purpose |
|-----------|---------|
| `lib_ui/` | Core TUI library (components, rendering, app loops) |
| `lib_driver_unix/` | Native terminal driver (Notty) |
| `lib_driver_js/` | Browser driver (xterm.js) |
| `lib_eio_app/` | Eio-based async applications |

## Quick Start

### Prerequisites

- OCaml 5.2+ with Reason
- opam (via Guix or system package manager)
- Node.js + npm (for web build)

### Build

```bash
# Install OCaml dependencies
opam install . --deps-only

# Build native
dune build

# Build for web
npm install
npm run build:js
```

### Run

```bash
# Native terminal
dune exec portfolio.terminal

# Web server
dune exec portfolio.web
```

## Documentation

- [Components](docs/COMPONENTS.md) - Creating custom UI components
- [Applications](docs/APPS.md) - Building app shells with TEA
- [Drivers](docs/DRIVERS.md) - Implementing platform drivers

## Tech Stack

- **Language**: Reason (OCaml syntax)
- **Rendering**: Notty (terminal), xterm.js (browser)
- **Async**: Eio (effects-based concurrency)
- **Compilation**: js_of_ocaml (OCaml to JavaScript)
- **Build**: Dune + rspack

## License

MIT
