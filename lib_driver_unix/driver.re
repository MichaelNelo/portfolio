module Mouse = {
  let sgr_on = "\027[?1006h";
  let any_event_on = "\027[?1003h";
  let off = "\027[?1003l\027[?1006l";

  let parse_sgr = (buf, len) =>
    if (len < 9
        || Bytes.get(buf, 0) != '\027'
        || Bytes.get(buf, 1) != '['
        || Bytes.get(buf, 2) != '<') {
      None;
    } else {
      let term_pos = ref(None);
      for (i in 3 to len - 1) {
        let c = Bytes.get(buf, i);
        if (c == 'M' || c == 'm') {
          term_pos := Some(i);
        };
      };

      switch (term_pos^) {
      | None => None
      | Some(pos) =>
        let is_release = Bytes.get(buf, pos) == 'm';
        let params = Bytes.sub_string(buf, 3, pos - 3);
        let parts = String.split_on_char(';', params);

        switch (parts) {
        | [cb_s, cx_s, cy_s] =>
          switch (
            int_of_string_opt(cb_s),
            int_of_string_opt(cx_s),
            int_of_string_opt(cy_s),
          ) {
          | (Some(cb), Some(cx), Some(cy)) =>
            let is_motion = cb land 32 != 0;
            let button_bits = cb land 3;
            let is_scroll = cb land 64 != 0;
            let x = cx - 1;
            let y = cy - 1;

            if (is_scroll) {
              None;
            } else if (is_release) {
              Some(`MouseUp((x, y, `Left, [])));
            } else if (is_motion) {
              Some(`MouseMove((x, y)));
            } else {
              let button: Tui.Event.mouse_button =
                switch (button_bits) {
                | 0 => `Left
                | 1 => `Middle
                | 2 => `Right
                | _ => `Left
                };
              Some(`MouseDown((x, y, button, [])));
            };
          | _ => None
          }
        | _ => None
        };
      };
    };

  let parse_keyboard = (buf, len) =>
    if (len == 1) {
      let c = Bytes.get(buf, 0);
      let normalized =
        switch (Char.code(c)) {
        | 127 => '\b'
        | 13 => '\n'
        | _ => c
        };
      Some(`KeyDown((normalized, [])));
    } else if (len == 3
               && Bytes.get(buf, 0) == '\027'
               && Bytes.get(buf, 1) == '[') {
      switch (Bytes.get(buf, 2)) {
      | 'A' => Some(`KeyDown(('k', [])))
      | 'B' => Some(`KeyDown(('j', [])))
      | 'C' => Some(`KeyDown(('l', [])))
      | 'D' => Some(`KeyDown(('h', [])))
      | 'Z' => Some(`KeyDown(('\t', [`Shift])))
      | _ => None
      };
    } else {
      None;
    };
};

include (
          {
            type t = {
              term: Notty_unix.Term.t,
              input_buf: bytes,
              orig_termios: Unix.terminal_io,
            };

            let make = () => {
              let orig_termios = Unix.tcgetattr(Unix.stdin);
              let raw_termios = {
                ...orig_termios,
                Unix.c_icanon: false,
                c_echo: false,
                c_isig: false,
                c_vmin: 1,
                c_vtime: 0,
              };
              Unix.tcsetattr(Unix.stdin, Unix.TCSANOW, raw_termios);

              let term = Notty_unix.Term.create();

              print_string(Mouse.sgr_on ++ Mouse.any_event_on);
              flush(stdout);

              {term, input_buf: Bytes.create(64), orig_termios};
            };

            let render = (t, image) => Notty_unix.Term.image(t.term, image);
            let clear = _ => ();

            let poll_events = t => {
              let len = Unix.read(Unix.stdin, t.input_buf, 0, 64);
              if (len <= 0) {
                [];
              } else {
                switch (Mouse.parse_sgr(t.input_buf, len)) {
                | Some(evt) => [evt]
                | None =>
                  switch (Mouse.parse_keyboard(t.input_buf, len)) {
                  | Some(evt) => [evt]
                  | None => []
                  }
                };
              };
            };

            let term_size = t => Notty_unix.Term.size(t.term);

            let exit = t => {
              print_string(Mouse.off);
              flush(stdout);
              Unix.tcsetattr(Unix.stdin, Unix.TCSANOW, t.orig_termios);
              Notty_unix.Term.release(t.term);
            };
          }: Tui.Driver.S
        );
