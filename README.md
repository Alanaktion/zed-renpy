# Ren'Py for Zed

Syntax highlighting for Ren'Py script files (`.rpy`, `.rpym`) in [Zed](https://zed.dev).

- Script, screen language, ATL and style statements
- Python highlighting in `python:` blocks, `$` lines, `define` and `default`
- `[interpolation]` and `{text tags}` inside strings
- Outline entries for labels, screens, transforms, styles, images and definitions

## Install

In Zed, run **zed: install dev extension** from the command palette and choose
this folder.

## Developing

The language files are in `languages/renpy/`; the grammar is in
`tree-sitter-renpy/`.

```sh
cd tree-sitter-renpy
npm install
npm run generate
npm test
```

Zed builds the grammar from the git commit named in `extension.toml`, not from
the working tree. After changing the grammar: regenerate, commit, set `rev` to
the new commit hash, delete `grammars/`, and rebuild the extension. Changes to
the `.scm` files only need a rebuild.

The commit named in `rev` must be pushed to GitHub before Zed can fetch it. To
try unpushed grammar changes, temporarily set the grammar's `repository` to a
`file://` path to your checkout.

## Limitations

The grammar is deliberately loose: it does not report syntax errors, and
keywords are recognized by their position in a line. An unusual statement may be
coloured as something else.

## License

[MIT](LICENSE)
