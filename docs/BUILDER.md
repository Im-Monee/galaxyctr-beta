# The Builder

The builder turns your disc image into everything the 3DS needs and copies it to the SD card.
It is one program per system, downloaded from [Releases](../../../releases/latest). It makes the
game for the New 3DS or for the Old 3DS, and asks which one at every build.

It opens a window: a start page, *Settings*, the build with its 6 steps, its progress and
everything it says, and a last page that says how it ended. Its questions open small dialogs
with the matching buttons or picker (a file, a folder, the SD card's drive). Without a display, or
with `--console`, it asks the same questions in a terminal. The window is
[`builder_window.py`](../tools/beta/builder_window.py), drawn with Qt (PySide6).

## New 3DS or Old 3DS

At every build a small window asks which console the game is for, with a button for each. The
answer is not saved, because each console needs its own CIA files.

| | New 3DS | Old 3DS |
|---|---|---|
| **For** | New 3DS, New 3DS XL, New 2DS XL | Old 3DS, Old 3DS XL, 2DS |
| **CIA files** | `GalaxyCTR-New3DS.cia` | `GalaxyCTR-Old3DS-1-game.cia` and `GalaxyCTR-Old3DS-2-start.cia`, install both |
| **Movies** | converted and copied | left out, so the build is shorter |
| **Other game files** | the same | the same |

An Old 3DS shows 2 icons in the HOME Menu. Open *Super Mario Galaxy*, which restarts the console
into the game. The other one, *DO NOT DELETE OR OPEN*, is the game itself. It has to stay installed,
and opening it crashes the HOME Menu ([why](DETAILS.md#11-new-3ds-and-old-3ds)).

On an Old 3DS the HOME button closes the game and restarts the console, as START and SELECT held
together do. What you did since the last save is lost.

With the kept game files, both versions come from the same folder. The disc image is not needed
again. After an Old 3DS build the converted movies wait beside the game, and the next New 3DS build
takes them back. If a release changed the version of the game files in between, they are converted
again. The folder holds the CIA files of the last build only.

The copy to the 3DS deletes from `cias/` the CIA files of the other console and of older releases,
so you cannot install the wrong one.

## The Game's Look

The window looks like the game, and everything in it comes from your own disc. Nothing of the
game is in the builder or this repository. Every graphic, colour and animation is used as it is.

**The first start.** Before anything else, your system's file dialog asks for your disc image, and
a small window reads it once. That window appears in the game's look as soon as the game's layouts
have come out of the disc, after a few seconds. The update check and everything after it wear the
same look. When the builder already knows the disc, it does not ask. You can choose *Later* and
build straight away. The build reads the disc anyway and makes the graphics too.

**What it takes from the disc.** The game's layouts, font, menu sounds, music and particle effects,
and the GalaxySky, CometNearOrbitSky and PowerStarHalo models. The window then draws them as the
game does.

**The title screen.** The window opens on the game's title screen: its sky with the comet, its
small shooting stars and the planet, the logo with its animations and lights, and its music. Where
the game asks to press A and B, it asks to press the Space bar. That leads to the main menu, and
each of its parts comes in from its own side.

**The main menu.** Behind the logo shines the PowerStarHalo, the light the game shows where a Power
Star is while the camera is still far from it. It fades in with its own animation, and its glow
flickers as in the game. The button at the bottom goes back to the title screen. The parts of the
menu leave the way they came while the music fades, and the title screen starts again from the
beginning. Its sky stays behind every page and keeps turning.

**Buttons.** Each button is the game's own. Its panes are in the same order (the shadow, the frame,
the face, the text, the shine), and it has the game's size. It plays its animations and sounds when
the pointer comes on it, leaves it and presses it. Every button casts the shadow of the galaxy's
Start button, as all the buttons of one game screen do. The mouse pointer is the game's pointing
hand.

**Panels, questions and messages.** They are the game's system window, the one that asks to create
a new save file, with its frame, its shadow, its text colour and the striped dimming behind it.
Short messages come up from the bottom of the window in the same style. In *Settings* they stay
between *Back* and *Save*. Words are in the font of the game's messages. Short words, fields and
choices use the Mii screen's page counter. The name of the page is at the top left, on the same
plate as the main menu's notes, with Mario's head.

**Choices.** The choice of keeping the game files and the number of FTP connections move with the
Mii screen's blue arrows, 1 step a press, with their animations and page sound. A button with the
font's open hand chooses a file or a folder.

**The steps of a build.** They are the pause menu's star places: an empty dark place until the step
is done, then the star on it. While the build is at work, the running step spins the star the game
shows while it saves. It does not spin while a question waits for you. A step that fails shows the
same red "no" sign as a stopped build.

**The end of a build.** A finished build shows the Power Star with the sound of a star collected. A
stopped one shows the camera's red "no" sign with the sound of the file select's refused choice.
Both pages lead back to the main menu with the same button.

**Music.** The Comet Observatory's music plays behind every page. The small button in the top right
corner pauses it, and it goes on from the same moment. That button is the pause menu's button for
Luigi's letter, with the music note of the game's message font in place of the letter. While the
music is off, the camera's small red "no" sign is on its corner and moves with the button.

**Motion.** When the system asks for less motion (on Windows, the *Animation effects* setting), the
window and its sky stand still. The main menu then says so, with a button that turns the setting
back on in Windows. Everything moves again at once.

**Settings.** They have 4 parts: *General*, *Video*, *Save data* and *HOME Menu banner*. *Video* holds:

- the frame rate: 60 by default, or 30, 120, 144, 165, 240, the screen's own, or no limit
- VSync
- which graphics card draws the window, on a computer with 2
- the motion: follow the system, always or still
- a frame rate counter

The game's own frames stay 60 a second. Past 60 its layouts are drawn in between, so the title
screen and the buttons move smoothly at any rate.

**Where it is kept.** In `GalaxyCTR-game-ui`, in your user settings folder (see
[Your Settings](#your-settings)), on your computer only. Every file of it is checked at each start.
If one was changed (a texture drawn over, for example) or deleted, the builder makes the whole set
again from your disc. Changed graphics are not used.

**What it needs.** OpenGL 2.1 or newer, for the window and for the 3DS loading screen. Without it a
message says how to install it on your system (the graphics driver on Windows, Mesa on Linux, 3D
acceleration in a virtual machine) and the builder does not start. The build runs in a process of
its own, below normal priority, so the window, its sky and its music stay smooth while the game
files are converted.

| File | What it does |
|---|---|
| [`builder_firststart.py`](../tools/beta/builder_firststart.py) | the first start's small window: asks for the disc and gets the builder ready in a process of its own |
| [`builder_assets.py`](../tools/beta/builder_assets.py) | copies the game's layouts (`LayoutData`), writes their textures and the font as PNG, and writes the sky model (`ObjectData/GalaxySky.arc`) for OpenGL |
| [`builder_font.py`](../tools/beta/builder_font.py) | traces the game's message font (`LayoutData/Font.arc`) into a small TrueType font, so the window's own words are in the game's font too |
| [`builder_loading.py`](../tools/beta/builder_loading.py) | makes the port's loading screen from your disc: the game's saving window with its turning star, the words "GalaxyCTR is loading..." and the saving sounds, shown on the 3DS before the title screen |
| [`builder_layout.py`](../tools/beta/builder_layout.py) | reads layouts (`.brlyt`), their animations (`.brlan`) and fonts (`.brfnt`), and draws them with OpenGL as `nw4r::lyt` does |
| [`builder_game.py`](../tools/beta/builder_game.py) | the game's buttons, windows and icons in the window, with the game's button controller (`ButtonPaneController`) |
| [`builder_sounds.py`](../tools/beta/builder_sounds.py) | plays the menu sound effects' sequences (`AudioRes/SMR.szs`) through a small copy of the game's sound driver (JAudio2) and writes them as WAV files |
| [`builder_music.py`](../tools/beta/builder_music.py) | turns the game's music streams (`AudioRes/Stream`) into WAV files and plays them round and round from their loop point, pausing where they are |
| [`builder_save.py`](../tools/beta/builder_save.py) | the Save File Converter: turns a Wii save (`GameData.bin`) into a GalaxyCTR save. The same layout, with each number in the 3DS's byte order and each name's hash as the 3DS game makes it, and the checksum made again |
| [`builder_particles.py`](../tools/beta/builder_particles.py) | copies the game's particle effects (`ParticleData/Effect.arc`) the title screen shows and runs and draws them as the game's particle system (JParticle) does |
| [`builder_exeicon.py`](../tools/beta/builder_exeicon.py) | on Windows, gives the builder program's own file the game's Power Star as its icon once your disc is read, and its first icon back when the disc image is gone. The new icon shows once the builder is closed, and no other file is left next to the program. Nothing of the game is in the published program |
| [`builder_halo.py`](../tools/beta/builder_halo.py) | draws the PowerStarHalo model (`ObjectData/PowerStarHalo.arc`) with its joints, its colour animation and its texture animation, behind the main menu's logo |
| [`builder_sky.py`](../tools/beta/builder_sky.py) | draws the skies with OpenGL, the title screen's too with its joints, texture animations and projection-mapped textures. Each material becomes a shader that does what the Wii's pixel stages do, with its hidden faces, its depth test and the title screen's lights from `ObjectData/LightData.arc`, in the order the game draws them (the opaque materials, then the translucent ones, each by name). The title screen's sky also has its small shooting stars, the particle effect the game puts on it. Without OpenGL the window keeps its own drawn sky |

## Steps

| Step | What it does | Source code |
|---|---|---|
| Update | Checks GitHub for a newer release. If there is one, downloads its source code and port program into `GalaxyCTR-Builder-files`. Without internet, uses the newest copy it already has. | [`launcher.py`](../tools/beta/launcher.py) |
| Console | Asks at every build whether the game is for a New 3DS or an Old 3DS. The answer decides the CIA files and whether the movies are converted ([details](#new-3ds-or-old-3ds)). | `ask_console`, `CONSOLES` |
| Logo | Asks at every build which logo the 3D HOME Menu banner shows: GalaxyCTR's or *Super Mario Galaxy*'s. | `ask_logo`, `LOGOS` |
| Settings | Asks once whether to keep the game files between builds, and saves the answer in `settings.txt`. | `ask_keep_files`, `Settings` |
| 1. Disc image | Asks for the disc image, in any format [nod-rs](https://github.com/encounter/nod-rs) reads (ISO, WBFS, RVZ and others). Checks that it is *Super Mario Galaxy*, USA, revision 0. An image that cannot be read yet is named as such: one still being copied or unpacked, an incomplete ISO, or one a cloud folder such as OneDrive keeps online. | `choose_disc`, `read_disc_info`, `disc_not_ready` |
| 2. Extracting | Checks the free space, extracts the disc and checks that `main.dol` is the original (SHA-1). Takes the HOME Menu icon and a flat banner from the game's own save icon, then makes the 3D banner (see [The 3D Banner](#the-3d-banner)). | `extract_disc`, `make_icon_and_banner`, `make_3d_banner`, `make_banner_sound` |
| 3. Converting | First the sounds, into the 3DS sound formats (`smg/files/NW4C`, with [pysar-core](https://github.com/Ogu-99/pysar_backend), about 10 minutes, only the first time with the kept files). Then the game files: byte order, textures, models, music, movies (H.264, with FFmpeg, downloaded if missing, only for a New 3DS), the game data inside `main.dol`, and the SD file cache. The longest step. | `convert_audio`, which runs [`nw4c_audio.py`](../tools/3ds/nw4c_audio.py), and `convert_files`, which runs [`convert_smg_files.py`](../tools/3ds/convert_smg_files.py) |
| 4. Building the CIA | Makes the icon and banner with bannertool, then the CIA with makerom from the port's program. The New 3DS gets 1 CIA file, the Old 3DS gets 2. | `make_cias`, `console_rsf`, [`cia_showcase.rsf`](../tools/3ds/cia_showcase.rsf) |
| 5. Copying to the 3DS | Says the build is complete and asks whether to copy now. Then asks how: over Wi-Fi with FTP (the address an FTP app on the 3DS shows, as `ip:port`, and how many files to send at once, 1 to 10, 5 by default) or to the SD card in this computer (its drive letter). Replaces the game files in `smg/` and deletes only the ones the new build no longer uses (on a card in this computer, the files already there unchanged are not copied again), **keeps your saves** (`smg/nand`), copies the CIA files to `cias/` and deletes there the ones of the other console and of older releases, and warns if the sound firmware is missing. If you copy later, it prints the steps to do it by hand and saves them in `install_guide.txt`. | `copy_now`, `copy_over_ftp`, `ftp_parallel`, `choose_sd_card`, `copy_to_sd`, `write_install_guide` |
| 6. Cleaning up | Deletes the temporary folder, also when a step failed. It keeps the folder when you copy later, or when you chose to keep the game files. | `build` |

Steps 1 to 6 are in [`galaxyctr_builder.py`](../tools/beta/galaxyctr_builder.py). The last
column names its functions.

If something goes wrong, the builder says what and why. Everything it printed is also in
`galaxyctr-builder-log.txt`, in your user folder.

## The 3D Banner

Mario and Luma fly in when you select the game in the HOME Menu, then hover in front of a window
into space. The logo above them is your choice.

**Changing the logo.** You can switch logos after a build with *Settings > HOME Menu banner > Change the
logo* (`LogoCard`, `change_logo`). This only builds a new CIA, for the same console as your last build.
Install it over the game. Your saves and the game files stay as they are. It takes about a minute if you
kept the game files. If you didn't, the builder needs the disc image and extracts it again first. The game
files on the 3DS also have to be from the same version of the builder. If they aren't, nothing is copied and
the builder tells you to run a full build.

**How it is made.** The banner and its sound are made from your disc, which takes about a minute. The files
in `branding/` only have our own parts (the sky, the trail, the lighting and the GalaxyCTR logo) and a recipe
for adding everything from the game:

| Part | Source on the disc |
|---|---|
| Mario and Luma | the vertices of `Mario.arc`, `MarioFace.arc`, `MarioHandL.arc`, `MarioHandR.arc` and `Tico.arc` |
| Mario's textures and blinking | the textures of `Mario.arc`, with the banner's own lighting |
| Mario's flying animation | `SpaceFlyLoop` in `MarioAnime.arc`, blended into the banner's pose |
| The 4 planets | their models, rendered as small textures |
| The sparkles | `ParticleData/Effect.arc` |
| The *Super Mario Galaxy* logo | `LayoutData/TitleLogo.arc` |
| The voice, *Super Mario Galaxy!* | `opening.bnr` (the Wii Menu banner), 6% faster to fit the 3DS's 3 second limit |

**Why it doesn't spin.** The HOME Menu slowly rotates every banner, and spins it when you blow into the
microphone. With the `IsModelCoordinate` flag, that rotation is sent to the GPU as a single matrix, and an
invisible mesh is drawn first to receive it. The banner's lighting tables end with 2 extra GPU commands that
reset the rotation before anything visible is drawn. The height isn't reset, so the banner still hops when
you blow.

If the banner can't be made, the builder tells you, uses the flat picture instead and continues the build.
On an Old 3DS, only the title you open has the 3D banner. The one you must not open keeps its warning sign.

The code is in [`builder_banner.py`](../tools/beta/builder_banner.py) and, for the planets,
[`builder_banner_planets.py`](../tools/beta/builder_banner_planets.py). The sound is made by
[`builder_banner_sound.py`](../tools/beta/builder_banner_sound.py).

## Where Everything Goes

On the SD card, the builder writes only these, and leaves everything else as it is:

| On the SD card | What it is |
|---|---|
| `smg/files/` | the game files, converted for the 3DS |
| `smg/native/` | the game's models, compiled for the 3DS's GPU (`.n3d`) |
| `smg/port/` | the game data that is inside `main.dol` on the disc |
| `smg/cache/` | the file cache, so the game finds its files faster |
| `smg/loading/` | the loading screen shown before the title screen |
| `smg/files_version.txt` | which version of the converted files this is |
| `smg/galaxyctr_files.txt` | the list of the files copied, so the next copy over FTP does not look through every folder. Written last. |
| `cias/GalaxyCTR-New3DS.cia` | on a New 3DS: the game, to install with FBI |
| `cias/GalaxyCTR-Old3DS-1-game.cia`, `cias/GalaxyCTR-Old3DS-2-start.cia` | on an Old 3DS: the game and the title that starts it, to install both with FBI |

`smg/nand/` holds your saves and `smg/log.txt` the game's log. A build never touches them.
Only the Save File Converter writes there, when you ask (see [Bringing Your Wii Save](#bringing-your-wii-save)).

On the computer:

| On the computer | What it is |
|---|---|
| your user settings folder (see below) | `settings.txt`, the game's look (`GalaxyCTR-game-ui`) and the release in use (`GalaxyCTR-Builder-files`) |
| the kept files' folder (`GalaxyCTR-files` by default) | only with `keep_files = yes`: `original/` (the disc as extracted), `game/` (the converted game), the CIA files of the last build, and `movies-<version>/` (the converted movies, kept aside after an Old 3DS build) |
| a temporary folder | without `keep_files`: the disc, the converted game and the CIA files. Deleted at the end, unless you copy later. |
| next to the builder | `install_guide.txt`, only when you copy later |
| your user folder | `galaxyctr-builder-log.txt`, the log of the last run |

## Your Settings

| File | |
|---|---|
| `settings.txt` | your answers: `keep_files` (yes or no), `work_folder` (where the kept files are), `disc_image` (the disc image chosen last), `look_disc` (the disc the game's look was made from), `ftp_address`, `ftp_connections` (1 to 10, 5 when missing, the last number chosen in the FTP copy's window), `last_sd_letter`, and `remember_window` (yes or no) with `window_geometry` (where the window was left: its position, its size as you dragged its borders, whether it was maximized, and the screen). The *Video* settings are here too. `console` (new or old) is the one of your last build. Only *Change the logo* uses it: a build asks every time. Change them in *Settings* (the FTP connections in the copy's window), edit the file, or delete it to be asked again. |
| `install_guide.txt` | the steps to copy the files by hand, when you chose to copy later. It is the only file made next to the builder. |

Everything else the builder keeps is in your user settings folder (`%APPDATA%\GalaxyCTR` on
Windows, `~/Library/Application Support/GalaxyCTR` on macOS, `~/.config/GalaxyCTR` on Linux):
`settings.txt`, the game's look (`GalaxyCTR-game-ui`) and the release in use
(`GalaxyCTR-Builder-files`). A builder program downloaded again into another folder finds them
there. What an older builder left next to the program is moved there the first time.

You can edit `settings.txt`, but each line must be a comment (starting with `#`), empty, or
`name = value` with a name from the list above (or one of the *Video* settings) written once,
and a value of the right kind: `yes` or `no`, a full path with its brackets closed, an address
such as `192.168.1.10:5000`, a number from 1 to 10, a single letter. If any line is wrong, the
builder empties the file at once, before it asks anything, and asks its questions again.

**Over Wi-Fi**, the game is thousands of files and each one costs a pause on the 3DS. So the
builder opens several FTP connections and each one sends the next file: one list of files,
largest first. A file whose transfer breaks is sent again on a new connection. If the FTP app
refuses some connections, the builder carries on with the ones it accepted.

With `keep_files = yes` the builder keeps the extracted disc and the converted game in a folder
you choose the first time (by default `GalaxyCTR-files`, next to the disc image). The next builds
do not ask for the disc image again, and they convert only the files a new release changes, so they
are much faster. The same folder serves the New 3DS and the Old 3DS
([details](#new-3ds-or-old-3ds)). It takes about 5 GB, and up to 9 GB while converting. The builder
checks the free space on its drive before it starts.

## Bringing Your Wii Save

In *Settings*, *Save data*, *Convert a Wii save* turns your Wii save into a GalaxyCTR save. Choose
the game's save file, `GameData.bin` (from Dolphin, or copied off a Wii with a save manager).
The builder then sends it over Wi-Fi with FTP or writes it to the SD card in this computer, in
`smg/nand/title/00010000/524d4745/data/`. The save already there is kept, renamed
`GameData_backup_<date>_<time>.bin`. To go back to it, give it its old name again.

The Wii's own SD card backups (`data.bin`) are encrypted and cannot be read. Copy the save out
with a save manager instead.

## Running It on macOS

Download `GalaxyCTR-Builder-macos-arm64.zip` (Apple silicon) or `GalaxyCTR-Builder-macos-x86_64.zip`
(Intel) and unzip it. It holds the app *GalaxyCTR Builder*. You can move the app to *Applications*
or keep it in a folder of its own. The install guide is saved next to it.

The app is not signed with an Apple developer account, so macOS stops it the first time. Open
*System Settings*, then *Privacy & Security*, and choose *Open Anyway* (on macOS 14 and older,
right-click the app and choose *Open*). After that it opens with a double click. You can also run
this in Terminal instead:

```sh
xattr -dr com.apple.quarantine "GalaxyCTR Builder.app"
```

The release also holds the bare program (`GalaxyCTR-Builder-macos-arm64` or `-x86_64`), for
the first builders, which replace themselves with it. Downloaded on its own it loses its
permission to run and macOS opens it in TextEdit: use the zip, or run
`chmod +x GalaxyCTR-Builder-macos-*` in Terminal first.

## Updates

In your user settings folder the builder keeps `GalaxyCTR-Builder-files`:

| In the folder | |
|---|---|
| `source/` | the source code of the release in use |
| `smg.elf` | that release's port program |
| `release.json` | which release that is |

At every start it asks GitHub for the latest release (pre-releases do not count). If that is
not the one in the folder, it downloads it, checks it, and only then replaces the folder's
copy. A failed download leaves the old copy as it was. Deleting the folder only means
downloading it again.

Only a change to the launcher or to the helper programs needs a new download of the builder
program. The builder then tells you so, with the link.

**To 0.27.0.** The 0.25.0 and 0.26.0 builders update themselves, with no new program to download. If
you kept the game files, the first update converts many of them again: models, effects, texts and
button icons. Coming from 0.25.0, the CIA files have new names, and the copy deletes the old
`GalaxyCTR.cia` from `cias/`. Your saves stay.

A builder program from before the window (the first releases, which ran in a terminal) replaces
itself. It downloads the new program for your system, puts it in its own place under the same
name, starts it and closes. If that fails, it builds in the terminal as before and gives the
link. How this works inside is in [DETAILS.md](DETAILS.md#8-the-builder-and-its-updates).

## Packing the Builder Yourself

Each release's source code (the *Source code* archives on the release page) holds everything
needed. With Python 3.12:

1. Install the packer, Qt and the sound converter:
   `pip install pyinstaller==6.22.3 certifi==2026.7.22 PySide6-Essentials==6.11.2 PySide6-Addons==6.11.2 pysar-core==0.1.0b1 zstandard==0.26.0`.
2. Put the 3 helper programs for your system in one folder:
   [nodtool](https://github.com/encounter/nod-rs/releases/tag/v2.0.0-alpha.12) (v2.0.0-alpha.12),
   [makerom](https://github.com/3DSGuy/Project_CTR/releases/tag/makerom-v0.19.0) (v0.19.0) and
   [bannertool](https://github.com/diasurgical/bannertool/releases/tag/1.2.0) (1.2.0). On macOS,
   bannertool has no ready-made program, so compile it from its source.
3. Get the port's program: `smg.elf` from the same release, or build it yourself
   ([BUILDING.md](BUILDING.md)) with `python tools/beta/build_builder.py --elf-only`.
4. Pack the builder:

   ```sh
   python tools/beta/build_builder.py --tools <helpers folder> --elf smg.elf --release-tag <release tag>
   ```

The program is written to `build/beta/dist/`. The release's own builders are made the same way
by [`builder.yml`](../.github/workflows/builder.yml).

To run the builder from the source without packing it
(`python tools/beta/galaxyctr_builder.py`), put the same 3 helper programs in
`build/beta/tools/<system>/`, for example `linux-x86_64` or `windows-x86_64`.
