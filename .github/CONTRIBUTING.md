# How to contribute

Thank you wanting to make a contribution to this project! This project relies on contributions from volunteers of all backgrounds.

Please note that by making a contribution to this project you are allowing the project to make unlimited use of your contribution. As with the rest of the project, new contributions will be made available freely under the classic MAME Non-Commercial License. **This license can be viewed at https://raw.githubusercontent.com/libretro/mame2003-plus-libretro/master/LICENSE.md**.

## Useful resources:
  * The [official libretro forums](https://forums.libretro.com/) are a good place to learn about libretro cores and ask for help troubleshooting issues
  * The [#programming channel in the libretro Discord chat server](https://discord.gg/mrGzVrT) is a good place to chat with other programmers who work on libretro cores

The source for this project is maintained via [Git](https://en.wikipedia.org/wiki/Git). For more info on how to use git [refer to their help](https://help.github.com/). 

## git workflow to propose improvements to a source file here:

1. Fork this repository to your own github account
2. `git clone` your copy of this repository
3. Create a new branch for your project
4. Make the changes to your branch
5. Compile and test your branch
6. `git push` your branch to github
7. Propose your changes using the button "New Pull Request"

## Changelog entries

Add a line to `CHANGELOG.md` for each change, in the section it belongs to. Each entry is one line starting with `* `, one game per line, in alphabetical order within its section (upper and lower case ignored, a leading "The" kept where the driver has it). A game or set that already has a line is not added again.

* **New games, New Clones, New Hacks**: sets that were not in MAME 0.78, the version the core started from. One line per set, its name exactly as the driver describes it, for example `* Mortal Kombat II (rev L3.0)`. No romset names, no code details, and no line that sums up several sets, such as `(all sets)` or `(bootlegs of the six FD1094 sets)`. A set with no parent, or whose parent is a BIOS (Neo-Geo, ST-V, ZN, Mega-Tech and the like), goes in New games; a clone of a game goes in New Clones; a hack or homebrew set goes in New Hacks. A set the driver flags `GAME_NOT_WORKING` gets no line until it works. A set that only renames a 0.78 set gets no line here: a rename of a set that worked goes in Misc Changes, a rename of a set that did not work goes in Games fixed under its name now. It is a rename only when the new set has the ROMs of the old one; a set with other ROMs is a new set, even with a similar name or the old set's romset name (when MAME renamed an old set and gave its name to a newer dump, the newer dump is the new set). Only sets that are built into the core get a line: sets inside an `#if` that no build enables (such as the `CPS2_BOOTLEG` sets) get none. An option or hack added to a set that already exists (a new DIP switch, a control option) is not a new set: it goes in Misc Changes. Games marked mature keep ` * Mature *` after the name.
* **Games fixed and now working**: sets that were in MAME 0.78 but did not work, under their name now. One line per set: its name exactly as the driver describes it, then ` - Romset ` and the romset in backticks, for example ``* Double Dragon (Japan set 1) - Romset `ddragonj` ``. Nothing after the romset: no explanation of the fix, no board name and no old set names. Each fixed set gets its own line, also when several sets of one game are fixed together.
* **Games now with sound, Games now with improved sound, Games now with sound sample support, Games supporting new and improved samples**: the game's name only.
* **New and/or Recommended Input Options and Settings**: new or changed core options and recommended settings for games.
* **Misc Changes**: every code change (drivers, CPU and sound cores, video, the libretro side), with the details left out of the sections above: what was fixed and how, the board or system, renamed sets (old and new names, both in backticks on the same line, for example ``* Sets renamed as in current MAME (`cps2.c`): `sfa3` is now `sfa3u` [MAMEDev, MistyDreams]``), files a romset now needs. End the line with the credits, for example `[MAMEDev, grant2258, claude]`.

Don't put several games in one line, and don't refer to tools or files that aren't in the repository. When a change is rolled back, its lines come out of the changelog too.

### Checking the changelog

Every pull request that changes the game lists must pass `tools/changelog_check.py`, so that everyone checks the changelog the same way. Run `python3 tools/changelog_check.py` in the repository; it must end with `0 errors`. It needs Python 3 and the C compiler that builds the core (`cc`, or set `CC` or `--cc`).

The script takes the sets the core builds from the source: `src/driver.c` and the drivers, through the C preprocessor, so only what a build includes counts. This gives the same sets, names, parents and flags as the XML dat the core writes ("Generate XML DAT" in the MAME menu), without building the core first. It takes the sets of MAME 0.78 from `tools/changelog_mame078.txt`: one line per 0.78 set with its status in 0.78 (`good`, `preliminary` for `GAME_NOT_WORKING`, or `broken` for a set that worked in 0.78 but was broken in the core and fixed later) and its name in the core now (`-` when the core no longer has it). A set that no line of the table names is a new set. A set whose parent is a BIOS root (`NOT_A_DRIVER`, such as `neogeo`) counts as a set without a parent, and a BIOS root itself needs no line. Every 0.78 set that worked and has another name now must have a line in Misc Changes with its old and its new name in backticks. When a pull request renames a set, it changes the set's name in the table too; the script stops with an error until it does.

The table is kept in the repository because it cannot be worked out from the source. The sets of 0.78 and their status come from the 0.78 source (commit 802efb1b), through the same preprocessor. Their names now come from the renames in MAME's history (mameinfo.dat), each one checked against the ROM CRCs of the 0.78 set and of the set now; ROMs alone are not enough, as region versions of a game share almost all of their ROMs (Strider 2, Rival Schools, Soul Calibur and others). The `broken` sets are the fixes in the core already listed in Games fixed. Neither the XML dat of the core nor its source knows which set was which in 0.78, so the table is only changed by hand: a set renamed in the core gets its new name, nothing else changes.
