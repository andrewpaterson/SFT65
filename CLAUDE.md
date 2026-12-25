# SFT65

Andre's SFT board, a single-board W65C816 computer, and the emulator for it.  It needs CommonLibraries checked out
beside it (`../CommonLibraries`), and nothing from HCP65 but for the programs in `Sprites`.  The board's own software is
the Andre65 repository.

## Layout

- `EmulatorPlan.txt`: the emulator's plan, its decisions and its questions.  `ProgramsPlan.txt`: programs for the board
  built by HCP65-IDE.  `TargetPlan.txt`: the SFT65C816 platform for HCP65-IDE, finished and kept as the record the IDE's checks cite.
- `Hardware/`: what is known of the board.  `Programming.md` is what a program sees, and what the emulator does;
  `Board Reconstruction.md` is the chips and how sure each connection is.  Andre's CPLD projects are kept as he wrote
  them: don't edit them.
- `SFT-Emulator/`: `SFTLib` (the machine), `SFTEmulator` (the window) and `TestSFTLib`, all in `SFTEmulator.sln`.
- `SFT65/SFTBoard/`: what a program for the board starts with: its start up and time, the pages, the pad.  A program's project
  lists its files.
- `Sprites/`: a program for the board, Maki walking, built by HCP65-IDE into a ROM (its `README.md`).  It needs HCP65
  beside SFT65.
- `Templates/`: programs for the board to start from, which HCP65-IDE's File, New, Project lists beside HCP65's when
  SFT65 is checked out beside it (its `README.md`).  `Board` is a ROM with the board's start up and a `main`.

## Building and testing

- Visual Studio: `SFT-Emulator/SFTEmulator.sln`, Release MSVC-x64.  TestSFTLib runs from its project folder.
- The emulator runs from `SFT-Emulator/SFTEmulator`: `--rom <Intel hex>` (Maki without it), `--fast`, `--gdi`,
  `--card <image>`, `--keep-card <file>`, `--serial-out <file>`, `--serial-in <file>`, `--serial-tcp <port>`;
  `SFT_EMULATOR_SECONDS=n` closes it after n seconds.  `--debug-tcp <port>`, `--debug-shm <name>`, `--debug-wait` and
  `--exit-on-detach` are for a debugger: HCP65-IDE's Debug > Attach to Emulator..., with a solution open whose
  configuration is for a W65C816 (HCP65Kernal.sln's Release|HCP65C816).
  The Reference build, `SFTEmulatorRef`, draws in memory, for checks: `SFT_EMULATOR_FRAMES=<folder>` saves pictures of its
  window and `SFT_EMULATOR_INPUT` presses keys and moves the pointer (`SFTRefInput.h`).
- `Sprites/SFTSprites.sln` is built by HCP65-IDE (F5 debugs it in the emulator) or
  `hcp65build SFTSprites.sln -config "Release|SFT65C816"`, not by Visual Studio.  A board program's configurations are
  `SFT65C816`'s, and its project imports `SFTBoard/SFTBoard.props`, the board's ROM layout.  F5 starts the SFT
  emulator for them without a tool (`HCP65_IDE_SFT_EMULATOR` names another), and their units are compiled with
  `__SFT65__` defined, where an HCP65's have `__HCP65__`.  HCP65-IDE's check `debug-sft-new-project` makes, builds and
  debugs `Templates/Board`.  TestSFTLib runs the ROM in its
  `Input/Sprites.hex`: copy the Release build's there when the program changes.
- HCP65's `Tests/Sweep.py` runs TestSFTLib with the other repositories' suites.

## Rules for the code

- Before searching the text for where a C++ symbol is defined, what uses, calls or overrides it, a class's bases and
  derived classes, or the pages that name it, ask the running IDE's index with the `hcp65` tools (`find_symbol`,
  `find_definition`, `find_usages`, `find_pages`, `find_hierarchy`, `find_callers`;
  `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/claude-tab.md`, "Asking the index").  It has unsaved edits, and tells one
  class's `Init` from another's.  A search is still right for what isn't a name: comments, strings, build files,
  assembly, code an `#if` leaves out.  With no IDE open on the code, or no such tools in the session, run
  `hcp65index -usages` or search.
- Before declaring a class or struct that holds other things (a list, a pool, a cache, a buffer kept) or hands
  out memory, look for one that exists: read the facilities page
  (`../CommonLibraries/Libraries/BaseLib/Docs/libraries/facilities.md`) and Choosing a Container (`baselib/choosing.md`
  beside it), and run `hcp65index -classes <words> [-holds pointer,count,self] <solution.sln>` (HCP65-IDE's
  `hcp65index`; `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding a class that already exists").  If a
  new one is written all the same, its commit message says what was looked for and why what was found wouldn't do
  (CommonLibraries' `ExistingFacilitiesPlan.txt` step 3).
- Each commit starts the Analyse command's run over its lines in the background, in this repository's two solutions (a
  post-commit hook, put in with `python3 ../CommonLibraries/analysis_hook.py install`).  The next commit prints what each
  run finished since found; `../CommonLibraries/analysis_hook.py status` lists the runs and `show [<commit>]` prints one.
  Answer a run's findings before committing again: change the code, or keep a finding out with
  `//noinspection <Check>: <reason>` on the line above it.  `ANALYSIS_HOOK=0` skips the run (a rebase, a series of
  mechanical commits).
- What the board does comes from its CPLD projects.  A guess about the board is one constant or one small function,
  with a question in the plan.

## Working in these repositories

<!-- This section is the same in every Codaphela repository's CLAUDE.md: change them together. -->

- Several Claude sessions work in these checkouts at once, on the main branch (no private branches or worktrees).
  Run `git status` before touching a file and leave other sessions' uncommitted work alone.  Stage and commit only
  your own files, by path: `git add <paths>` and `git commit -m "..." -- <paths>`; never `git add -u`/`-A` or
  `commit -a`, and not `repos.py commit` (it stages everything).  Check `git show --stat HEAD` after.
- Commit messages have no Co-Authored-By line.  Make commits logical: one change each, its tests with it.
- Bring work from a copy into the main checkout with a 3-way merge (`git merge-file`, or `diff -u base mine |
  patch`), never by copying files over it: another session may have changed the target since.
- Before building a step of a shared plan, `git fetch` and read `git log HEAD..origin/<branch>` for the plan's
  files: a session on another machine may have done it.
- Every plan starts with its status lines, before its title: `Status: <state> <date> — <what is done, or why>`, the
  state one of in progress, not started, parked, finished, won't do or reference (a record or rulings), then
  `Next:` and `Waiting on the user:` lines when there are any.  A new plan is written with them, and the commit that
  builds a step of a plan, or parks or ends it, updates them (a finished plan kept as a record has the Status line
  only).  `python3 ../CommonLibraries/plans.py` lists every repository's plans from them (the plan of plans; `-all` adds the finished
  ones).
- The shared build folders (`../build/*`) can hold binaries linked from another session's half-finished edits.  A
  failure seen only there: build the same sources in a private build folder; if that passes, rebuild the shared one
  clean.  Tests rewrite `Output/` in their project folder: run from a copy of that folder when another session may
  be running the same suite.
- Build, run and measure in Release x64 by default; Debug for full test sweeps or chasing a problem.  Say which build
  a number came from.  A speed claim that feeds a decision needs a like-for-like A/B (same commit but the change, in
  the whole test program) judged by instruction counts (callgrind) with the clock beside them.
- Never add or change a `.inspections` file, which turns the Analyse command's checks off for a folder, unless told to.
  Keep one finding out with a `//noinspection <Check>: <reason>` comment, and say if a check looks wrong for the code.
- A decision the user states while planning settles that question only: plan with them, and wait to be told to
  build.
- Put decisions to the user one at a time, each explained plainly (what changes, what it costs), with the
  recommended option first, especially outside their speciality.
- Show images as full `file://` paths to the real files; don't make enlarged copies.
- Every tracked file says what it is (`HCP65/Website/tools/check_files.py`, in the website's build): an item of its
  project (plans and notes too), test data, or a row of the `README.md` of a folder above it, whose table
  (`| Files | Are | From |`) says source, generated (with the command and its inputs) or third-party (with where from
  and which version).
- Code files are LF.  `.sln`, `.vcxproj` and `.filters` keep their own line endings and BOM: most are CRLF with a BOM,
  but some are LF (WindowLib's, the IDE's, LogiCim's, many of HCP65's) and some `.sln` have no BOM.  Edit them as
  bytes, matching the file (`git ls-files --eol` says which), and check `git diff --stat` shows only your lines.
  Test `Input` files are kept byte for byte.
- A thread object (a `CWorkerThreadJobs` or `CNativeThread` field or global) is marked for the Analyse command's
  ThreadRole check (`BaseLib/ThreadRole.h`; CommonLibraries' `ThreadSafetyPlan.txt` step 26): `THREAD_NAME(Name);`
  beside it declares its thread and `THREAD_ROLE(Name);` goes on the line above it; a function handing a job on to it
  through a function pointer has `THREAD_RUNS(Name);` above its declaration, and one waiting for a thread by other
  means (a condition variable) `THREAD_WAITS(Name);`.  A mark goes before a declaration, never in a function's body.
