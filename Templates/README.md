# Templates

Programs for the SFT board to start from, each a folder HCP65-IDE's File, New, Project makes a project of, beside
HCP65's (HCP65's `Templates/README.md` says how a template is written; the IDE's `templates.md`, New Projects).  The IDE
lists them when SFT65 is checked out beside it.  Each folder builds as it is, with HCP65-IDE or `hcp65build`.

- `Board`: a ROM for the SFT board.  `Stripes.hcp65workspace` opens `Stripes`, which builds `stripes.rom` and the same as
  Intel hex, `stripes.hex`, in its `Debug|SFT65C816` and `Release|SFT65C816` configurations: it draws coloured bars,
  moved up and down by the first SNES pad.  Its project imports `SFTBoard/SFTBoard.props`, the board's ROM layout, and
  builds SFT65/SFTBoard's start up with it.  F5 debugs it on the SFT emulator, the platform's own: build
  `SFT-Emulator/SFTEmulator.sln` (Release x64) once first.

| Files | Are | From |
|---|---|---|
| `**/*.hcp65workspace` | Source | Written here: the workspace a project made from the template is opened as. |
| `*/Template.xml` | Source | Written here: what New Project makes of the folder. |
