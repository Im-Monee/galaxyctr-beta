# Contributing

To report a bug, create a new post in the **#bug-reports** forum of the
[Discord server](https://discord.gg/Fftp79uaJ7) (preferred), one post for each problem, or open an
[issue](https://github.com/Im-Monee/galaxyctr-beta/issues) on GitHub.

> [!IMPORTANT]
> The game rewrites its log every time it starts. After a crash or a bug, **copy the log and the
> crash file to your computer before you play again**, or they are lost.

## What a Report Must Include

- **What happened, from the last time you started the game.** Step by step: where you went and
  what you did **before** the problem, then what happened. The log only covers that last start.
- **Screenshots taken only with the Rosalina menu** (see below). The only photo of the screen that
  helps is one of Luma3DS's crash screen, next to the crash file.
- **Videos**, only when the problem is **not** about graphics, taken with a phone or a capture
  device.
- **The crash file** after a crash. It **must** be the one that matches the log, from the same
  start of the game.
- **Your console model**, New or Old, for example New 3DS XL or 2DS. The game does not
  behave the same on both, so a report without the model is hard to use.
- **The game's version.** It is on the first lines of `log.txt`.
- **The files** below.

On an Old 3DS, movies and some effects are off on purpose. Before you report something missing,
check [the list](https://github.com/Im-Monee/galaxyctr-beta/blob/main/docs/DETAILS.md#temporarily-off-on-the-old-3ds).

> [!WARNING]
> Screenshots, logs and anything else from **emulators** are not accepted. The port is tested on
> real consoles only.

## Files to Send

| File | Where | When |
|---|---|---|
| **Game log** | `sdmc:/smg/log.txt` | for every problem with the game |
| **Crash file** | the newest `.dmp` file in `sdmc:/luma/dumps/arm11/` | after a crash (Luma3DS shows an exception screen and saves it) |
| **Screenshots** | `sdmc:/luma/screenshots/` | strongly recommended |
| **Builder log** | `galaxyctr-builder-log.txt` in your user folder on the computer | only for problems with the builder |

## Taking a Screenshot

When the problem is on screen, press **L + Down + Select** to open the Rosalina menu, choose
**Take screenshot**, then press **B** to go back to the game. Both screens are saved in
`sdmc:/luma/screenshots/`.

## Sending the Files

1. Turn the console off and put the SD card into your computer. You can also copy the files
   over the network with an FTP app such as ftpd.
2. Copy the files from the paths above.
3. Create a post in the **#bug-reports** forum. Give it a short title that says what went wrong,
   then write the steps from the list above.
4. Attach the files by dragging them into the post. On GitHub, put the `.dmp` file in a `.zip`
   first.

## Code

Pull requests are welcome. The port's code and its design are described in
[the documentation](https://github.com/Im-Monee/galaxyctr-beta/blob/main/docs/README.md).

- Every change to Petari's decompiled code stays under `#ifdef __3DS__`, so the Wii build stays
  identical, and is listed in
  [PENDING_DECOMP_CHANGES.md](https://github.com/Im-Monee/galaxyctr-beta/blob/main/platform/3ds/PENDING_DECOMP_CHANGES.md)
  ([why](https://github.com/Im-Monee/galaxyctr-beta/blob/main/docs/DETAILS.md#3-the-wii-build-stays-identical)).
- Each new block of port code opens with a section box that says in plain English what it does
  and why, and lines whose purpose is not obvious get a comment
  ([how](https://github.com/Im-Monee/galaxyctr-beta/blob/main/docs/DETAILS.md#9-reading-the-code)).
- Commit messages say what changed and why, in full sentences.

### How Pull Requests Are Accepted

This repository is generated from a separate development tree, so pull requests are not merged
here directly. An accepted change is applied in the development tree and ships with the next
release. The pull request is then closed with a comment that says so. You are credited in the
release notes and in [CREDITS.md](https://github.com/Im-Monee/galaxyctr-beta/blob/main/docs/CREDITS.md).
