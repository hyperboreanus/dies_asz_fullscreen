# This was made with Claude (AI), tested by myself.
# Malie display patcher

A small Windows patcher that writes the changes from `malie_patch.dll` directly
into `malie.exe`, so the DLL is not needed to run the game. It does not ask for
administrator rights.

The patch sizes the game to the largest 4:3 area that fits the screen (up to
3840x2880) and scales the graphics to match.

## Use

1. Put `malie_patcher.exe` in the game folder and run it. You can also drag
   `malie.exe` onto it.
2. Confirm. A `.bak` copy of the original is kept.
3. To remove the patch, run the patcher again.

It patches only if all 58 locations hold the expected original bytes. If the
game is under Program Files, copy the game folder somewhere you can write to.

## Build

Needs LLVM (`clang`, `lld-link`, `llvm-dlltool`, `llvm-rc`) and a POSIX shell.
No Windows SDK or C runtime is used.

    ./build.sh

## Test

    cc -Isrc tests/test_core.c -o test_core
    ./test_core path/to/malie.exe

The tests cover the patching logic only. The Windows dialogs and file handling
have no automated tests.

## Layout

| Path | Contents |
| --- | --- |
| `src/core.h` | Portable verify, patch and restore logic |
| `src/main.c` | Windows front end |
| `src/win32.h` | Minimal Win32 declarations |
| `src/patches.h` | Byte table generated from the DLL |
| `tools/gen_patches.py` | Regenerates `patches.h` |

No game files are included. You need your own copy of the game.
