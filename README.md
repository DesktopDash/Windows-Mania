<p align="center">
  <img src="assets/wordmark.png" width="500" alt="Sonic Windows Mania">
</p>

Bring Sonic Mania onto your Windows desktop. Run across windows, build courses,
add buddies and rivals, and take on boss encounters adapted for desktop play.

Created and maintained by **DesktopDash**.

**Unofficial fan project. A legitimate local copy of Sonic Mania is required.**
This project is not affiliated with or endorsed by SEGA. Retail game data is not
included in application downloads.

![Sonic Windows Mania gameplay thumbnail](assets/launch-thumbnail.png)

[Watch the gameplay showcase on YouTube](https://youtu.be/lHt4wFXbRSA)

## What you can do

- Play as Sonic, Tails, Knuckles, Mighty or Ray.
- Run and jump on desktop windows, or create movable dummy windows as platforms.
- Add CPU buddies and opponents, with local multiplayer for up to five players.
- Play 30 boss encounters, individually or in normal, hard and random boss rush.
- Place items, enemies, platforms, overlapping terrain, ramps, loops and corkscrews.
- Spawn random items, monitors and rings with custom batch sizes, timing and variant filters.
- Build with functional water, bouncy slime, animated scenery and supported stage objects.
- Scale the game down and choose which displays and desktop floors it uses.
- Use animated stage backgrounds, scrolling options and music from your own game data.
- Let up to five characters explore and interact independently in Free Roam.
- Customize dummy tabs with media, colors, per-face collisions and surface properties.
- Configure keyboard/controller profiles, move HUDs and check for updates.
- Customize abilities, behavior, controls and presentation from the right-click menu.

## Download and install

**[Download Version 1.4 for Windows](https://github.com/DesktopDash/Windows-Mania/releases/download/v1.4/WindowsMania-1.4-win64.zip)** · [Release notes and checksum](https://github.com/DesktopDash/Windows-Mania/releases/tag/v1.4)

To get started:

1. Install Sonic Mania locally through Steam on a **64-bit Windows** computer.
2. Open this repository's **Releases** section and download its attached Windows
   application ZIP. GitHub's automatic “Source code” archives are for development.
3. Extract the entire ZIP into a new folder. Do not run the EXE from inside the ZIP.
4. Launch **Windows Mania.exe** or **Start Windows Mania.cmd**. Keep
   **Game.dll** and the other supplied files beside the EXE.
5. The launcher searches Steam libraries for your local **Data.rsdk**.
6. At the title screen, press **Enter**, **Space** or controller **Start**, or
   click Sonic or the emblem.
7. Right-click a character or the Mania stats to open the settings menu.

You do not need Python or a compiler to run a prebuilt release.

If an update seems unstable on your computer, try an [older release](https://github.com/DesktopDash/Windows-Mania/releases). Keep your previous installation until you are happy with the update.

See [installation and updates](docs/INSTALL.txt) for manual data-path setup,
preference migration and resetting settings. Do not upload or share Data.rsdk.

## Controls

| Input | Action |
| --- | --- |
| Arrow keys | Move, look up and crouch |
| Space | Jump |
| Down + Space | Spin dash |
| V | Transform when Super forms are enabled and the character is eligible |
| X | Enter or leave item debug mode |
| E | Enter or leave the level builder |
| R | Reset the main character |
| Right-click a character or stats | Open settings |
| Mouse drag | Pick up characters and supported placed objects |
| Middle-click an item, terrain piece or boss | Remove it |
| F8 | Toggle keyboard control |
| Ctrl + Alt + F12 | Exit |

Controller and co-op options are available in the right-click menu. Controlled
characters have separate Mania stats. The menu also provides pause, sound,
background, item-spawning and building options.

Click a character or placed item to focus the game before using keyboard controls.

### Item debug mode

Press **X** to enter or leave debug mode. Use the **arrow keys** to move the
placement preview, **A** for the next item, **D** for the previous item, and
**S** to cycle its variants. Press **Space** or **Z** to place the selected item.
Press **Tab** to cycle categories and **C** to rotate directional objects. Captions identify the selected item and variant. Hold A, S or D to cycle faster after one second, then faster again after three seconds. Items can also be selected through
the right-click menu's **Spawn at mouse (Mania debug objects)** submenu.

### Level builder

Press **E** to enter or leave the level builder.

| Input | Builder action |
| --- | --- |
| Arrow keys | Move the placement preview |
| L / P | Next / previous act |
| A | Cycle terrain categories |
| S / D | Next / previous piece |
| Space or Z | Place the selected piece |
| Backspace | Erase terrain at the preview |
| U | Undo the last terrain edit |
| Y | Redo the last terrain edit |
| Mouse drag | Reposition placed terrain |
| Middle-click | Delete a placed terrain piece or object |

**Level building** groups the Normal and Simple catalogues above shared editing
and layout controls. Five save/load slots persist between launches. **Clear layout**
deletes a selected saved slot; **Delete all tiles** clears the current build.
Layout saves include terrain, water and slime, while ordinary debug items are
not included. Pieces can overlap, and moving or removing a piece reveals what
is underneath. **All** groups act chunks by vertical section, with optional
whole-section placement.

Supported act sections contain functional water and compatible native scenery
animations. Water options include still pools, separate surface variants and
transparent purple Chemical Plant water. Chemical liquid and slime work with
syringes. Green Hill and Chemical Plant also offer supported stage objects and
terrain interactions.

### Random spawns

Open **Random spawns** from the main right-click menu. Configure items, monitors
and rings separately, with item selection, batch sizes and repeat intervals
starting at **0.1 seconds**. Item arrows select which variants may spawn.

### Opponents

The main **Opponents** menu includes spawning, controller control, cooperation,
S monitors and respawn settings. Choose whether opponents remain when you die,
despawn, or finish their battle before you return. By default, you respawn normally
and opponents remain.

## Display and behavior

**Display settings** contains game scale and display selection; changes take
effect after restarting. **Behavior > Desktop floors** controls each active
display's floor. Disabled floors act as death pits; placed terrain and windows
remain usable surfaces.

**Character** groups player selection, Buddy and Buddy settings. Buddies leave
with the player on exit by default; that setting can be turned off.

**Multiple bosses (will break things)** allows desktop bosses of the same or
different types together. It is experimental and initially off. Tab-based
encounters remain exclusive, and boss rushes remain sequential.

Optional local CSV performance reports are available from the right-click menu.
See [performance testing](docs/PERFORMANCE-TESTING.md).

## Screenshots

The captures below show the application running on a real Windows desktop.
Visible folders, Steam and other application windows are part of that demonstration.

### Sonic on a tab with Mania stats

![Sonic on a tab with Mania stats](assets/screenshots/sonic-tab-stats.png)

### Sonic and Tails on desktop tabs

![Sonic and Tails on desktop tabs](assets/screenshots/window-platforming.png)

### Five-player local multiplayer

![Five players as Sonic, Tails, Knuckles, Mighty and Ray with separate stats](assets/screenshots/five-character-play.png)

### Five-player boss fight

![Five players taking on Heavy King](assets/screenshots/heavy-king-battle.png)

### Phantom Egg battle

![Super Sonic facing Phantom Egg on the desktop](assets/screenshots/phantom-egg-battle.png)

### Course building

![Placed terrain and loops alongside folders and Steam](assets/screenshots/course-building.png)

### Title screen

![The Mania title emblem displayed over the desktop wallpaper](assets/screenshots/title-screen.png)

## Report a problem

Use the repository's bug-report form. Include the version, Windows version,
display setup, controllers, number of players, affected encounter and steps
to reproduce. Say whether the app closed or gameplay froze while audio continued.

See [troubleshooting](docs/TROUBLESHOOTING.txt). Review logs and recordings for
personal information before sharing them. Do not include retail game data,
passwords or access tokens.

## Build from source

Desktop adapters and the native game/engine patches are in [Source](Source).
See the [build guide](docs/BUILD.md) for the pinned upstream revision, required
tools and build command. Retail assets are required separately to run the result.

## Credits and licenses

Project direction, release artwork and gameplay recordings: **DesktopDash**.
The desktop-play concept was inspired by **Sonic WindowsZone**.

The project uses the
[Sonic Mania decompilation](https://github.com/RSDKModding/Sonic-Mania-Decompilation)
and its RSDKv5 dependency. Original game and engine work, decompilation work and
third-party libraries retain their authors' credits and license terms.

Infinity HUD icon: [Icons8](https://icons8.com).

See [credits](docs/CREDITS.txt) and [license information](LICENSES.md).
The bundled licenses are not replaced by a blanket project-wide license.

Project code is AI assisted, all art human made.
