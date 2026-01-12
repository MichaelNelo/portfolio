// Cliente web usando Tui_eio directamente
module TuiApp = Tui_eio.App.Make(Tui_js.Driver);

let () =
  Eio_js_backend.start(() => {
    let init = App.Portfolio.init;
    let view = App.Portfolio.view;
    let update = (state, msg) => (
      App.Portfolio.update(state, msg),
      TuiApp.Cmd.none,
    );
    let subscriptions = (_, _) => ();

    TuiApp.run(~init, ~view, ~subscriptions, ~update);
  });
