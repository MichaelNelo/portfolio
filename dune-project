(lang dune 3.20)

(name portfolio)

(generate_opam_files true)

; (source
;  (github username/reponame))

(authors "Michael Nelo <michaelnelo66@outlook.com>")

(maintainers "Michael Nelo <michaelnelo66@outlook.com>")

; (license LICENSE)
; (documentation https://url/to/documentation)

(package
 (name portfolio)
 (synopsis "My very own portfolio")
 (description
  "This portfolio showcases some of the side-projects I'm most proud of. Meant to be run in web or in terminal")
 (depends
  ocaml
  reason
  dream
  tyxml-jsx
  notty
  brr
  eio
  eio_main
  js_of_ocaml
  js_of_ocaml-ppx
  base
  (merlin :with-dev-setup)
  (utop :with-dev-setup)
  (ocp-indent :with-dev-setup)
  (dune :build)
  (ocamlformat :with-dev-setup)
  (ocaml-lsp-server :with-dev-setup)
  (watchexec :with-dev-setup))
 (tags
  (web tui portfolio)))
