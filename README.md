## What is MAME 2003-Plus?
[![pipeline status](https://git.libretro.com/libretro/mame2003-plus-libretro/badges/master/pipeline.svg)](https://git.libretro.com/libretro/mame2003-plus-libretro/-/commits/master)

MAME 2003-Plus (also referred to as MAME 2003+ and mame2003-plus) is a libretro arcade system emulator core with an emphasis on high performance and broad compatibility with mobile devices, single board computers, embedded systems, and similar platforms.

In order to take advantage of the performance and lower hardware requirements of an earlier MAME architecture, MAME 2003-Plus began with the MAME 2003 codebase which is itself derived from xmame 0.78. Upon that base, MAME 2003-Plus contributors have backported support for an additional 350 games, as well as other functionality not originally present in the underlying codebase.

## What games are supported?
View our [live compatibility table](https://buildbot.libretro.com/compatibility_lists/cores/mame2003-plus/mame2003-plus.html) built using datmagic, a tool created by the MAME 2003-Plus team. Datmagic auto-generates a compatibility table based on the latest XML DAT file. See an incorrect entry? Create a new issue to let us know! This allows us to keep the compatibility table as accurate as possible by fixing it at the source.

**Authors:** MAMEdev, MAME 2003-Plus team, et al (see [LICENSE.md](https://raw.githubusercontent.com/libretro/mame2003-plus-libretro/master/LICENSE.md) and [CHANGELOG.md](https://raw.githubusercontent.com/libretro/mame2003-plus-libretro/master/CHANGELOG.md))

# Documentation
User documentation for MAME 2003-Plus can be found in the **[libretro core documentation library](https://docs.libretro.com/)**.

Developer documentation can be found in **[the MAME 2003-Plus wiki](https://github.com/libretro/mame2003-plus-libretro/wiki)**.

## Development chat
#programming channel of the [libretro discord chat server](https://discordapp.com/invite/C4amCeV).

## Romsets and how to build them for this core

**mame2003-plus was originally built from the MAME 0.78 codebase, meaning that 95% or more of MAME 0.78 romsets will work as-is in mame2003-plus, where they immediately benefit from its bugfixes and other improvements.** In order to play the new games and games which received ROM updates in mame2003-plus, you will need to find or build the correct romsets.

**[Read more about rebuilding romsets in the libretro core documentation for mame2003-plus](https://docs.libretro.com/library/mame2003_plus/#Building-romsets-for-MAME-2003-Plus)**.

## Want to contribute using AI?

Contributions made with the help of AI tools (LLM coding assistants and similar) are **not forbidden**. They are reviewed exactly like any other contribution, so they must follow the MAME 2003-Plus development codeline. You are the author: you must understand every line you submit, have tested it yourself, and be able to answer review questions about it.

Before opening a pull request, make sure that:

**The code builds everywhere the core is built**
- It is **C89** (ANSI X3.159-1989):
  - no `//` comments, no declarations after statements (`-Werror=declaration-after-statement`), no variable-length arrays (`-Werror=vla`);
  - no C99 headers such as `stdint.h` or `stdbool.h`: use the MAME types (`UINT8`, `INT32`, `UINT64`, ...) and the `INLINE` macro.
- It uses no C99-only library calls (`logb`, `round`, `snprintf`, ...), or it provides a C89 fallback (see #2086).
- It builds with the legacy MSVC toolchains (2003, 2005, 2010, 2017, 2017-UWP), on ARM (32 and 64 bit) and on Darwin (macOS, iOS, tvOS), with no new compiler warnings.

**Backports follow current MAME and the 0.78 API**
- Set names, ROM names, CRC/SHA1, inputs, DIP switches and game flags match current MAME, and merged romsets work.
- Code taken from current MAME is adapted to the MAME 0.78 API of this core (memory maps, `mem_mask`, timers, interrupts). Modern MAME frameworks are not imported.
- Save states work: new state is registered with `state_save_register_*`, and a save state reloaded gives the same frames.
- `CHANGELOG.md` and `metadata/mame2003-plus.xml` are updated for new or changed games.
- The `CHANGELOG.md` entries follow the rules in [CONTRIBUTING.md](.github/CONTRIBUTING.md#changelog-entries), and `tools/changelog_check.py` reports `0 errors`.

**The changelog is checked with `tools/changelog_check.py`**

Write your lines in the game lists of `CHANGELOG.md` by the rules, but don't check them by eye or let an AI tool guess them: run the script, fix what it reports, and run it again until it says `0 errors`.
- Run `python3 tools/changelog_check.py` in the repository. It needs Python 3 and the C compiler that builds the core (`cc`, or set `CC` or `--cc`).
- It reads the sets the core builds from the source (`src/driver.c` and the drivers, through the C preprocessor, so only what a build includes counts) and the sets of MAME 0.78 from `tools/changelog_mame078.txt`, and compares every line of New games, New Clones, New Hacks and Games fixed and now working with them. It reports, with the line number: a name that is not the driver's, a set that is not working, a set that was already in 0.78 in a new-game list, a new set in Games fixed, the wrong section, more than one romset on a line, a note after the romset, lines out of alphabetical order, repeats, and every new or fixed set that has no line.
- It also lists every commit after the one in `tools/changelog_base.txt` that changes the code (`src/`, `jni/`, the Makefiles) but not `CHANGELOG.md`. Give each of them its lines (Misc Changes at least), then set `tools/changelog_base.txt` to the last commit you checked. It cannot tell whether an existing line is still right, so read the lines of the code you changed.
- When your change renames a set, change its name in `tools/changelog_mame078.txt` too; the script stops with an error until you do. The table is in the repository because the core cannot work it out: it holds each MAME 0.78 set, its status then and its name now, from MAME's rename history checked against the ROMs. Don't regenerate it; see [Checking the changelog](.github/CONTRIBUTING.md#checking-the-changelog).

**The pull request is easy to review**
- One topic per pull request, submitted as **a single squashed commit**.
- No debug code, logging or test scaffolding is left in.
- Changes to shared code (CPU cores, sound chips, `src/*.c`) do not change other drivers, or the pull request says which drivers are affected and how they were tested.
- The pull request description includes:
  - what changed and why;
  - **non-regression tests**: the games you tested, compared with current MAME and with the core before your change (screenshots, audio, save states);
  - **a performance comparison with current MAME** for the affected games.

See also [CONTRIBUTING.md](.github/CONTRIBUTING.md) for the git workflow and the license terms that apply to every contribution.
