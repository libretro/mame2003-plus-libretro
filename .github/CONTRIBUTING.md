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

The script also checks that no code change is left out. `tools/changelog_base.txt` holds the commit up to which every commit has been checked for changelog lines. Every commit after it that changes `src/`, `jni/` or a Makefile and does not change `CHANGELOG.md` is an error, with its hash and subject: add its lines, then set `tools/changelog_base.txt` to the last commit you checked (`git rev-parse HEAD` of the master your branch is on). `--base <commit>` checks from another commit. The script cannot tell whether an existing line is still right, for example a game whose flags changed: read the lines of what you changed. It needs the git history; in a shallow clone it stops with an error, and outside a git checkout it only says so.

The table is kept in the repository because it cannot be worked out from the source. The sets of 0.78 and their status come from the 0.78 source (commit 802efb1b), through the same preprocessor. Their names now come from the renames in MAME's history (mameinfo.dat), each one checked against the ROM CRCs of the 0.78 set and of the set now; ROMs alone are not enough, as region versions of a game share almost all of their ROMs (Strider 2, Rival Schools, Soul Calibur and others). The `broken` sets are the fixes in the core already listed in Games fixed. Neither the XML dat of the core nor its source knows which set was which in 0.78, so the table is only changed by hand: a set renamed in the core gets its new name, nothing else changes.

### Updating the changelog by hand

A pull request that adds its own lines to `CHANGELOG.md` needs nothing more than `0 errors`. The steps below are for when code went into master without changelog lines: the next person who changes the changelog gives those commits their lines.

**The example, with two real commits:** `tools/changelog_base.txt` says `d97e113e`, and master is at `4c63971e`. Since the base, two commits went into master without changelog lines: the `LSB_FIRST` change (`6a064919`) and the namconb1 sound fix (`4c63971e`).

**Step 1: start from current master and run the checker.**

```
git checkout master
git pull
python3 tools/changelog_check.py
```

It ends with:

```
2 commits since d97e113e
commit 6a064919 "Define LSB_FIRST on little-endian builds, V60 opcode reads as in MAME (#2272)" changes the code but not CHANGELOG.md: give it its lines, then set tools/changelog_base.txt to the last commit checked
commit 4c63971e "namconb1: C7x sound MCU clock and two-way shared sound RAM (#2271)" changes the code but not CHANGELOG.md: give it its lines, then set tools/changelog_base.txt to the last commit checked
2 errors
```

Each error is one commit that needs lines.

**Step 2: make a branch for your changelog update.**

```
git checkout -b changelog-update
```

**Step 3: look at what each commit changed.** Read the commit message and the diff, and check the game flags, because a flag change can need a line in a game list:

```
git show 4c63971e
git show 4c63971e -- src/drivers/ | grep '^[-+].*GAME'
```

For `4c63971e` the grep shows this for all 12 NB-1 sets (here the first one):

```
-GAMEX( 1994, nebulray, 0,        namconb1, namconb1, nebulray, ROT90, "Namco", "Nebulas Ray (World)", GAME_IMPERFECT_SOUND )
+GAMEX( 1994, nebulray, 0,        namconb1, namconb1, nebulray, ROT90, "Namco", "Nebulas Ray (World)", 0 )
```

So the sound is better and no longer flagged imperfect. `6a064919` changes no game flags, only the build (`Makefile`, `jni/Android.mk`) and the V60 CPU core.

**Step 4: write the lines in `CHANGELOG.md`.**

Every commit gets a line in Misc Changes, with what changed and the credits:

```
* Namco NB-1 sound: the C7x sound MCU at the right clock (the M37702 divides the C75 crystal by 2; the sound program ran twice as fast, which made the music scratchy) and the sound work RAM shared both ways between the main CPU and the MCU (J-League Soccer V-Shoot no longer restarts its crowd effect 120 times a second); the sound now matches MAME 0.289 and is no longer flagged imperfect [grant2258, claude]
* `LSB_FIRST` is defined on little-endian builds (Makefile and Android), so the code taken from MAME that tests it takes the little-endian path; V60 opcode reads as in MAME [grant2258, claude]
```

When the flags changed, the game lists need lines too:

| What the diff shows | Where the line goes | Example line |
| --- | --- | --- |
| `GAME_NOT_WORKING` removed from a set that was in MAME 0.78 | Games fixed and now working, one line per set | ``* Namco Classic Collection Vol.2 - Romset `ncv2` `` |
| a set added to `src/driver.c` and its driver | New games, New Clones or New Hacks, one line per set | `* Penguin Adventure (bootleg of MSX version, encrypted)` |
| `GAME_NO_SOUND` removed | Games now with sound, the name only | `* Namco Classic Collection Vol.1` |
| `GAME_IMPERFECT_SOUND` removed from a set that is already in a sound list | no new list line, only Misc Changes | (the NB-1 line above) |
| a set renamed | Misc Changes with both names in backticks, and the new name in `tools/changelog_mame078.txt` | ``* Sets renamed as in current MAME (`cps2.c`): `19xx` is now `19xxu` [MAMEDev]`` |

Then read the existing lines about the same games or driver and fix any that are wrong now. Here the Namco NB-1 line in Misc Changes said the sound was "flagged imperfect", so those words come out. The checker cannot see this.

**Step 5: move the base up to the master you checked.** You are still on master's last commit, because your own commit is not made yet:

```
git rev-parse HEAD > tools/changelog_base.txt
```

`tools/changelog_base.txt` now holds the full hash of the master commit you started from: here `4c63971edc35b79144fc685306be06c10e09d552`.

**Step 6: run the checker again until it says `0 errors`.**

```
python3 tools/changelog_check.py
```

If it reports a game-list line (wrong name, wrong section, not sorted, two romsets on a line), it gives the line number: fix it and run the checker again. When it is clean it ends with:

```
0 commits since 4c63971e
0 errors
```

After your commit it says `1 commits since 4c63971e`: your own commit, which changes `CHANGELOG.md`, so it counts as covered.

**Step 7: commit both files together and open the pull request.**

```
git add CHANGELOG.md tools/changelog_base.txt
git commit -m "CHANGELOG: the Namco NB-1 sound fixes and LSB_FIRST"
git push origin changelog-update
```

Submit it as one squashed commit. To look at older commits without changing the file, use `python3 tools/changelog_check.py --base <commit>`.
