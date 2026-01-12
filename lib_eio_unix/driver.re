module Mouse = Tui_unix.Driver.Mouse;

module type Config = {
  type stdin_ty;
  type stdout_ty;
  let stdin: Eio.Resource.t(stdin_ty);
  let stdout: Eio.Resource.t(stdout_ty);
};

module Make =
       (
         C:
           Config with
             type stdin_ty = Eio_unix.source_ty and
             type stdout_ty = Eio_unix.sink_ty,
       )
       : Tui.Driver.S => {
  let winsize_fd = fd =>
    Eio_unix.Fd.use_exn("winsize", fd, Notty_unix.winsize);

  type t = {
    trm: Notty.Tmachine.t,
    obuf: Buffer.t,
    ibuf: Cstruct.t,
    mutable pending_resize: option((int, int)),
    original_termios: Unix.terminal_io,
    stdin_fd: Eio_unix.Fd.t,
  };

  let write = t => {
    Buffer.clear(t.obuf);
    Notty.Tmachine.output(t.trm, t.obuf);
    Eio.Flow.copy_string(Buffer.contents(t.obuf), C.stdout);
  };

  let make = () => {
    let stdin_fd = Eio_unix.Resource.fd(C.stdin);
    let stdout_fd = Eio_unix.Resource.fd(C.stdout);

    let original_termios =
      Eio_unix.Fd.use_exn("tcgetattr", stdin_fd, fd => Unix.tcgetattr(fd));
    Eio_unix.Fd.use_exn(
      "tcsetattr",
      stdin_fd,
      fd => {
        let raw = {
          ...original_termios,
          Unix.c_icanon: false,
          c_echo: false,
          c_isig: false,
          c_ixon: false,
          c_vmin: 1,
          c_vtime: 0,
        };
        Unix.tcsetattr(fd, Unix.TCSANOW, raw);
      },
    );

    let trm =
      Notty.Tmachine.create(~mouse=false, ~bpaste=false, Notty.Cap.ansi);
    switch (winsize_fd(stdout_fd)) {
    | Some((w, h)) => Notty.Tmachine.set_size(trm, (w, h))
    | None => ()
    };
    let t = {
      trm,
      obuf: Buffer.create(4096),
      ibuf: Cstruct.create(1024),
      pending_resize: None,
      original_termios,
      stdin_fd,
    };
    write(t);
    Eio.Flow.copy_string(Mouse.sgr_on ++ Mouse.any_event_on, C.stdout);
    t;
  };

  let render = (t, image) => {
    Notty.Tmachine.image(t.trm, image);
    write(t);
  };

  let clear = _ => ();

  let poll_events = t => {
    let parse_input = (bytes, len) => {
      switch (Mouse.parse_sgr(bytes, len)) {
      | Some(evt) => [evt]
      | None =>
        switch (Mouse.parse_keyboard(bytes, len)) {
        | Some(evt) => [evt]
        | None => []
        }
      };
    };

    switch (t.pending_resize) {
    | Some((w, h)) =>
      t.pending_resize = None;
      [`WinResize((w, h))];
    | None =>
      let len = Eio.Flow.single_read(C.stdin, t.ibuf);
      let bytes = Cstruct.to_bytes(~len, t.ibuf);
      parse_input(bytes, len);
    };
  };

  let term_size = t => Notty.Tmachine.size(t.trm);

  let exit = t => {
    Eio.Flow.copy_string(Mouse.off, C.stdout);
    assert(Notty.Tmachine.release(t.trm));
    Eio_unix.Fd.use_exn("tcsetattr", t.stdin_fd, fd => {
      Unix.tcsetattr(fd, Unix.TCSANOW, t.original_termios)
    });
    write(t);
  };
};
