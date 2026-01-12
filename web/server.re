open Tyxml;

let index_page = {
  <html>
    <head>
      <title> {Html.txt("Portfolio - Michael Nelo")} </title>
      <link
        rel="stylesheet"
        href="https://cdn.jsdelivr.net/npm/xterm@5.3.0/css/xterm.css"
      />
      <style>
        {|
          body {
            margin: 0;
            padding: 0;
            background-color: #000;
            display: flex;
            justify-content: center;
            align-items: center;
            overflow-x: hidden;
            height: 100vh;
          }
          #terminal {
            margin-top: 2rem;
            margin-bottom: 2rem;
            padding-left: 1.25rem;
            width: 100%;
            height: 100%;
          }
        |}
      </style>
    </head>
    <body>
      <div id="terminal" />
      <script _type="module" src="/client.bundle.js" />
    </body>
  </html>;
};

let () =
  Dream.run @@
  Dream.logger @@
  Dream.router([
    Dream.get("/", _ =>
      Dream.html(Format.asprintf("%a", Html.pp(), index_page))
    ),
    Dream.get("/client.bundle.js", Dream.from_filesystem("web", "client.bundle.js")),
    Dream.get("/client.bundle.js.map", Dream.from_filesystem("web", "client.bundle.js.map")),
  ]);
