# Maki walking

A ROM for the SFT board, as HCP65's `SPRITES.EXE` is a program for the HCP65: the first SNES pad walks Maki left and
right across a stage, behind its flower.  The board has no blitter, so the processor draws everything: at most 40,500 of
the 210,000 clocks of a frame (in the emulator, the Release build).

- `Sprites.cpp` is the program, `Pictures.asm` draws, and `../SFTBoardLib` starts it and keeps its time.
- It needs HCP65 beside SFT65, for Libc65 and the compiler, and HCP65-IDE to build it.  The emulator and its tests don't:
  the tests run the built ROM in `TestSFTLib/Input/Sprites.hex`.

## Building and running

- In HCP65-IDE: open `SFTSprites.sln` and press F5.  Its configurations are the SFT board's, `Debug|SFT65C816` and
  `Release|SFT65C816`, and the IDE debugs them in the SFT emulator (the Release x64 build, on Windows
  `SFT-Emulator/x64/Release`, on Linux `../build/SFTEmulator`), so build `SFT-Emulator/SFTEmulator.sln` first.
- Or `hcp65build SFTSprites.sln -config "Release|SFT65C816"`, which writes `Output/SFT65C816/Release/Sprites.rom` and the
  same as Intel hex, `Sprites.hex`, for a ROM programmer or the emulator's `--rom`.
- The project names only its image: the board's ROM layout is `../SFTBoardLib/SFTBoard.props`, which it imports.
- After changing the program or its pictures, copy the Release `Sprites.hex` into `TestSFTLib/Input` and run TestSFTLib.

| Files | Are | From |
|---|---|---|
| `Images/Pictures.hex` | Generated | `python MakePictures.py`, in `Images`, from `TestSFTLib/Input/Graphics.sft` and HCP65's `Sprites/Images/MakiWalk.png` and `Flower.png`. |
