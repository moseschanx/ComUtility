# resources/fonts: the terminal's icon font

The terminal draws the icons of shell prompts (powerlevel10k, starship) and of `eza` / `lsd` file
listings with this font when the chosen terminal font has no glyph for them, so they appear without
installing a Nerd Font. Embedded in every executable through `../resources.qrc`
(`:/fonts/SymbolsNerdFontMono-Regular.ttf`) and registered by `TerminalWidget::iconFontFamily()`.

| File | Contents |
| --- | --- |
| `SymbolsNerdFontMono-Regular.ttf` | Nerd Fonts 3.5.1 "Symbols Only", the Mono variant: icons only, no letters (about 2.6 MB). From `NerdFontsSymbolsOnly.tar.xz` of <https://github.com/ryanoasis/nerd-fonts/releases/tag/v3.5.1>; sha256 of the file `fe471e538392f51910faab985fa8e192a39dd3426125edd15b71b3680df0e749` |
| `LICENSE-NerdFonts.txt` | The licence shipped in that archive (MIT) |

Check the file after replacing it:

```bash
sha256sum resources/fonts/SymbolsNerdFontMono-Regular.ttf
```

To update: replace the file with the same member of a newer release, update the version and the
sha256 above, then run `tst_terminalwidget` (the case `iconGlyphsUseTheBundledFont`; with
`SU_TEST_SNAPSHOT_DIR=<folder>` it also writes two pictures of a prompt and a listing to look at).
