<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="XGRA. USA. The same race, run faster. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of XGRA: Extreme G Racing Association (USA)*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **XGRA: Extreme G Racing Association (USA)**, PlayStation 2, SLUS-20632. Its executable has the debug info, so types, names, source files and lines are the originals. It is optimised.
A prototype of September 2002, built without optimisation, has a decompilation of its own (https://github.com/Byrgenwerth-Labs/xgra-prototype-decomp), and this one started from that source.

**Progress: 2,541 of 2,547 functions** of the game's own code compile to the original's bytes, 98.84% of 1,050,044 bytes, and 118 of the 124 files are complete, constants included.
Six functions are missing, one in each of the other files: `notes/open/` has the best version of each, with what differs.

NOTES.md says what differs from the prototype, how the compiler was found, which odd forms the source has and why, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the release's executable in `orig/` as `SLUS_206.32.elf` (12,104,796 bytes). SHA-1: `e442b3063ad9dd5515d1071204e0ba4ff14ab7d4`
2. Get `ee-gcc2.95.3-114` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and Sony's
   preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py` has to come first: it writes `include/xg4fonts_data.h`, without which XG4FONTS.c doesn't compile. Then `python tools/build.py --types`: all 7,213 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` (about a minute) must say `2541 of 2547 functions match` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

Two tools use the prototype as well, if you have it. `tools/proto.py` reads its source: set `HH_PROTOTYPE` to the folder of a clone of its repository. `near` reads its executable, `orig/SLES_000.00`
(SHA-1 `d3f700c5545f447dacd966306c179b3d34e660fc`); with that file in place, `extract.py` also writes `config/prototype_locals.csv` anew. Nothing else needs them.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py CycleUpdatePosMat                  # instructions with source lines, inlined functions, variables with registers
python tools/show.py XG4/CODE/main/src/cycle.c          # a file's functions, in order
python tools/proto.py CycleUpdatePosMat                 # the prototype's version, without its asserts (-a: with them)
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match CycleUpdatePosMat                       # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match XG4/CODE/main/src/cycle.c               # one line for each function in the file
build/bin/near CycleUpdatePosMat                        # near-twins in this game and in the prototype
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the records suggest another form. In optimised code many of these lines come from inlined functions and mean nothing.
- `CONSTANTS`, `ORDER` and `DECLARE` lines are about the constants and variables of a file as a whole. `ABSENT` is a static function that nothing calls yet, so that the compiler drops it.
- "2 files count without their lost texts": game.c and XG4Camera.c have texts that no code reads. NOTES.md, "Lost texts".
- The machine drafts of `build/bin/draft` are made for unoptimised code. Here 21 of the 2,547 functions match untouched (`bash tools/draft_measure.sh`), so they are no help.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->2,541 of 2,547 functions matched (99.76%), 1,037,900 of 1,050,044 bytes (98.84%).

<!-- whole:figures -->With the libraries that the program contains: 3,285 of 3,506 functions (93.70%), 1,185,628 of 1,243,572 bytes (95.34%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/xgra-usa-decomp) shows these.

<!-- linked:figures -->Linked: 88 of 120 files, 427,956 of 1,050,044 bytes (40.76%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 1,050,044 of the 1,302,556 bytes of code in the executable (81%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 123 | 16,332 | part of every PS2 game |
| Logitech's library for steering wheels | 30 | 7,500 | Logitech's |
| Without a name: the space between functions, and small pieces of the libraries |  | 7,040 |  |

The programs for the vector units, 51,328 bytes, are here: 1 file in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_206.32.elf vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: part of Sony's libraries, zlib 1.1.3, and `Spline.cpp` and `Bezier.cpp` of `Libraries/MATHS`; and those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 806 functions 744 match (147,728 bytes), with everything they refer to; 62 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. Some files are still in several pieces, with a number at the end of the name (`graphdev_2.c`). The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which files</b></summary>

`src/` is the original's `X:/Dev/`: `XG4/CODE/main/src/cycle.c`, `Libraries/MATHS/inc/vecmat.h`. The files keep the spelling of the debug info. An inline function of a header stands once, in its header; the debug info tells which
instructions came from which of its lines, and `config/inlines.csv` has the result.

**In `named/`:** zlib and the two C++ files of MATHS (`Spline.cpp`, `Bezier.cpp`). Sony's, Logitech's and the C library have no debug info; part of Sony's is in `named/`, the rest is left out. `tools/game.h` and the top of `tools/stabs.py` decide this.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems ProDG for PS2, `ee-gcc2.95.3-114` (`cc1.exe`), C |
| Assembler | SN's own, `ps2eeas.exe` of the same release |
| Preprocessor | Sony's `2.9-ee-991111` |
| Flags | `-O2 -g -G8 -ffast-math`, for all files; assembler `-g -G8`. Not `-fno-common` |

NOTES.md has the test of the combinations. There are no workarounds in the compiler.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C and the headers with inline functions, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/xg4fonts_data.h` | not in the repository: the game's fonts, which `extract.py` writes from your executable. git ignores the file |
| `include/library.h` | our macros, and what the game uses of other people's libraries: functions, registers and values. Written by hand |
| `include/names.h` | constants that no debug record has: first the original's names, which the prototype's asserts give, then names of ours, each group with its proof. Written by hand |
| `config/functions.csv`, `headers.csv`, `header_lines.csv`, `variables.csv`, `symbols.csv`, `prototype_locals.csv` | generated by `extract.py`: functions, lines of headers, variables and symbols, and the prototype's locals |
| `config/inlines.csv` | generated by `tools/inlines.py` from the functions that match: which inline function stands on which lines of a header or a .c file |
| `config/original_asm.csv`, `accepted.csv`, `lost_texts.csv` | functions that were assembly in the original; single places with a form that a rule forbids, each with its evidence; texts that no code reads. `rules` and `compare.py` check them. AGENTS.md says when |
| `config/toolchain.json` | compiler, flags, and the include folders of each project |
| `docs/idioms.md` | which C gives which instructions. The first section is about this release |
| `notes/open/` | the best version of each function that doesn't match, or matches only with guessed statements, `NAME.c` |
| `NOTES.md` | what is known about the game's source and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again. A round on the finished source (2026-12-25, `mutate -s src -n 1 -r 20261225`) planted 1,761 mistakes. 1,635 of them compiled, and 6 of these still
matched. All were read, and none is a hole: they compile to the same code (an index inside `sizeof`, the size in a pointer cast twice, two `case`s with equal arms), stand behind a `return`, or change the size of a local array within its
padding. In another test each of the 23,841 addresses in the matching functions was changed in the original, one at a time. All but 14 were noticed, and in those the other address holds the same value. NOTES.md, "How far the checks can be
trusted", has the details.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- Six functions are open.
- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The names of about 300 locals, of many constants and of about 30 inline functions are ours or the prototype's, because this release's debug info doesn't have them.
- Several forms of source can give the same optimised code. Where the records suggest another form than ours, `match -l` says so; these notes were not settled one by one.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. One source file, XG4FONTS.c, was nothing but the game's fonts as numbers (90,760 bytes):
they aren't here either, and step 3 of the setup takes them from your executable. The texts that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
