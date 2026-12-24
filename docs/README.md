# Documentation

Generated documentation lives in `docs/` and is checked in so Context7 can
ingest it directly.

Run this command from the repository root to regenerate everything:

```sh
nix shell nixpkgs#doxygen nixpkgs#pandoc -c bash scripts/gen-docs.sh
```

`Doxyfile` emits the HTML build under `.cache/doc/html` and Docbook XML under
`.cache/doc/docbook`; the script converts the public headers, structs, and
README main page into Markdown.

Layout:

- `docs/api/mainpage.md` - README overview.
- `docs/api/headers/<header-slug>.md` - public header reference pages.
- `docs/api/structs/<struct-slug>.md` - public struct reference pages.
- `docs/wiki/` - flat, safe wiki page names for both Codeberg and GitHub wikis.
  `Home.md` is the landing page and `_Sidebar.md` is the page index.

Wiki sync uses two repository secrets on GitHub:

- `GH_WIKI_TOKEN` pushes `docs/wiki/*.md` to the GitHub wiki repository.
- `CODEBERG_WIKI_TOKEN` pushes `docs/wiki/*.md` to
  `codeberg.org/h4rl/mozzarella.wiki.git` using the `h4rl` account.

Each wiki repository must exist before the workflow can clone it. The workflow
only syncs on pushes to the default branch or on tags.
