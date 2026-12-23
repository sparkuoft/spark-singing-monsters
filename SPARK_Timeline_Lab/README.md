# SPARK ECE3 Timeline Lab

Start with `docs/GM_GUIDE.md`. The complete function contracts are in `docs/FUNCTION_SPECS.md`.

This is a C++17 laptop test harness for Aynaz and Sidney. No ESP32, audio files,
Arduino libraries, internet connection, Python, CMake, or FreeRTOS is needed to run it.
A **native C++ compiler** is required; VS Code and Arduino IDE alone do not supply one
that compiles this program for your laptop.

The package contains one finished assignment function (`clearTimeline`) and 14 TODO
functions. The fake clock, fake output, queue helper, fixtures and test runner work.
Playback, recording and muting functions are deliberately not implemented yet.
The simulator tests **your C++ function bodies**, not a separate Python/JavaScript model.

Verified in a Linux native GCC environment: initial run 8 PASS, 0 FAIL,
55 INCOMPLETE (63 tests); the generated single-file build has identical results.
The Windows/macOS launcher instructions are provided but were not executed on
those operating systems. See `docs/STARTER_TEST_RESULTS.txt` for the initial test log.

## First run in VS Code

1. Extract the ZIP. Open the `SPARK_Timeline_Lab` folder with **File > Open Folder**.
2. Open **Terminal > New Terminal**. Run the commands below in that folder.
3. First run the worked example, then your assigned group, then all tests.

Windows PowerShell or Command Prompt:

```text
.\run_tests.cmd --group clearTimeline
.\run_tests.cmd --demo
.\run_tests.cmd --group clearTrack
.\run_tests.cmd --all
```

macOS or Linux:

```text
sh run_tests.sh --group clearTimeline
sh run_tests.sh --demo
sh run_tests.sh --group clearTrack
sh run_tests.sh --all
```

To see available tests use `--list`. Add `--trace` to a test command for output
commands, e.g. `--group updateSoundProduction --trace`. Until that function is
written, those tests report INCOMPLETE and cannot produce a genuine playback log.
The demo's adapter section sends manual example commands and is labelled accordingly.

VS Code also offers these commands under **Terminal > Run Task**. Do not use
"Run active file": this project needs all four `.cpp` files linked together.

## Reading results

- PASS: the assertions for this test held.
- FAIL: a function returned an unexpected result, changed the wrong data, or sent
  an incorrect output command. Read the reported expression/line.
- INCOMPLETE: a required function returned `Result::NotImplemented`. This is expected
  for the starter. It is neither a pass nor proof of a bug in a finished function.
- Compiler errors: the program could not run. Fix the first useful error before testing.

Exit codes: 0 = selected tests all passed; 1 = at least one test failed;
2 = unfinished functions remain; 64 = bad command/group; 69 = missing compiler.
An all-tests run is expected to exit 2 initially. VS Code may display this as a
nonzero task exit; read the summary before assuming setup failed.

## Compiler setup

Check `g++ --version` (Windows/Linux) or `clang++ --version` (macOS).
An ESP32 cross-compiler, such as `xtensa-esp32s3-elf-g++`, cannot make a laptop executable.

- Windows: follow Microsoft's [MinGW-w64 setup](https://code.visualstudio.com/docs/cpp/config-mingw).
  Use its current MSYS2 installation steps. With the default UCRT64 install,
  `run_tests.cmd` also checks `C:\msys64\ucrt64\bin`. Restart VS Code after PATH changes.
- macOS: follow Microsoft's [Clang setup](https://code.visualstudio.com/docs/cpp/config-clang-mac).
  Its command-line developer tools provide clang++; no ESP32 is required.
- Linux: use your distribution's native GCC/g++ toolchain. The script detects g++ or clang++.

No-install fallback: `online_single_file.cpp` contains the same starter and tests in
one translation unit. It can be pasted into a C++17 online compiler. That sends the
code to that service; choose one you are comfortable using. For a default run, leave
the command-line arguments empty; the starter runs all tests in that case. It is a generated snapshot,
so use the normal source files for collaborative work. If you edit the normal files,
regenerate it with `python3 make_online_bundle.py` before using this fallback again.

## Files to work on

| File | Purpose |
|---|---|
| `include/Timeline.h` | Fixed-capacity data model, four tracks, clock/output interfaces |
| `include/Functions.h` | Agreed function signatures; both developers use this contract |
| `src/TimelineFunctions.cpp` | Worked example and timeline editing assignments |
| `src/PlaybackFunctions.cpp` | Recording, playback, mute and notification assignments |
| `src/Support.cpp` | Ready-made names, fake sample durations, bounded notification queue |
| `sim/Fakes.h` | Pretend clock and output recorder; laptop-only |
| `tests/TestMain.cpp` | Independent fixtures, assertions and regression tests |
| `docs/GM_GUIDE.md` | Meeting walkthrough, first assignment and learning resources |
| `docs/FUNCTION_SPECS.md` | Complete v1 contract, assumptions and integration rules |
| `docs/INTEGRATION.md` | How this work will join the existing firmware |

`SoundProduction&` is a reference to one shared ECE3 context. Unlike the older
proposal's `Timeline&` alone, it also gives a function recording/mute state, time
and output access. Do not copy it or let another task modify its fields directly.
Fixtures are allowed to set fields directly ONLY to establish a known starting state.

## Collaboration

Add this folder as a new `timeline_lab/` folder on a working branch based on
`sound_production`. Keep `motor_output/` as the tested hardware baseline for now.
The new data model is not a drop-in replacement for the old `Timeline` aggregate.
After the portable functions pass, reuse these same core files with an ESP32
clock/output adapter. Do not maintain a second copy of the algorithms for hardware.

No repository commits or remote changes were made by preparing this package.
Only source files are shipped, not a platform-specific executable.
