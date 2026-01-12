let () = {
  Eio_main.run(env => {
    module Config = {
      type stdin_ty = Eio_unix.source_ty;
      type stdout_ty = Eio_unix.sink_ty;
      let stdin = Eio.Stdenv.stdin(env);
      let stdout = Eio.Stdenv.stdout(env);
    };
    module EioDriver = Tui_eio_unix.Driver.Make(Config);
    module Runner = Tui_eio.App.Make(EioDriver);

    let update = (state, msg) => {
      let state' = App.Portfolio.update(state, msg);
      (state', Runner.Cmd.none);
    };

    Runner.run(
      ~init=App.Portfolio.init,
      ~view=App.Portfolio.view,
      ~subscriptions=(_, _) => (),
      ~update,
    );
  });
};
