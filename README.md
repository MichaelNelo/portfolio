# Portfolio

A TUI-looking portfolio that runs both in the browser and native terminal.

* To take a look at it on web [go here](https://google.com)!.
* To take a look at it through your terminal run `curl somewhere | sh`.

## Rationale

If the portfolio interested you enough to come to this section, first of all, thanks! I take it both as a genuine achievement and huge compliment to have made someone curious enough to come here, specially knowing a TUIP won't resonate with everyone.

### Why a TUI Portfolio?

In my opinion, web portfolios built via CMS/SSG/SPA/SSR are great for showcasing all kinds of web development skills and look very appealing and beautiful, however, in the end, from a development point of view, the skills involved in creating a web portfolio require less backend development skills and more frontend and fullstack skills.

Web portfolios created via web frameworks (either fullstack or SPAs) can't manage to capture and showcase the daily skills, challenges and tools a backend programmer uses throughout a project, let alone through their professional life.

Thanks to the awesome project [XTerm.js](https://xtermjs.org/), TUIs are no longer confined to desktop shells, but can share the same browser all web devs love (or hate). TUIs and CLIs are the way of the backend developer, I belive every single one of us ends up here eventually. So I decided to create a portfolio that not only would share my skills and work as a backend developer, but also would "immerse" the viewer in the same kind of environment every backend developer is used to seeing and has ended up either hating, or loving (which is my case).

### Why Ocaml?

After reasoning why I went for a TUI 

## TUI Library

Taken straight out of my favourite library/language for UI programming, the TUI library built for this protfolio leverages The Elm Architecture for building rich interfaces that react to both Keyboard and Mouse interactions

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
