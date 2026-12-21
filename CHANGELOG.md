# Windows Mania 1.4

Build your desktop into a stage, bring it to life with Free Roam, and explore new Studiopolis objects and animated scenery!

## Free Roam

- Let up to five characters explore your desktop independently. Choose the cast and how many characters appear.
- Characters interact with windows, dummy tabs, terrain and supported objects, collect rings, break monitors and react to enemies.
- Each character uses their own abilities, including Tails flying, Knuckles climbing and gliding, Mighty hammer dropping and Ray swooping through the air.
- Added playful encounters and friendly attacks without losing rings or lives. Tails can offer rides to higher places!
- Pick characters up or take control yourself. They return to automatic control after ten seconds without gameplay input, outside Debug and the level builder.
- Characters respawn indefinitely. Free Roam includes options for window pushing and showing or hiding character HUDs.

## Studiopolis and level building

- Added Studiopolis Act 1 and Act 2 objects, enemies and native platform variants, including TV transports, popcorn machines, film reels, lottery machines, funnels and path inverters.
- Added animated Studiopolis scenery, TV displays and connector rails, plus character and object silhouettes in the appropriate stage panels.
- Added placement-preview route guides for TV transports and satellites.
- Organized supported platforms by act and behavior, with shorter captions and static variants where appropriate.
- Builder sections can reach beyond screen edges while keeping a small tile strip visible for grabbing. Off-screen portions remain available for moving, Undo/Redo and saved layouts.

## Dummy-tab overhaul

- Choose normal collision, run through or go behind. Configure collision separately for the top, bottom, left and right to create jump-through platforms and other layouts.
- Add bouncy, slippery, sticky or damaging surfaces to a whole tab or individual faces. Bouncy tabs include visible deformation and Mania slime sounds.
- Toggle whether each tab can be pushed or stays above focused windows.
- Customize accent and body colors, and save colors for newly created tabs.
- Display local images, GIFs, supported videos or YouTube videos inside dummy tabs.
- Added media volume, mute and looping controls. Media starts muted and videos loop by default.
- Change tab settings without the right-click menu closing after every selection.
- Surface properties are also available for individual desktop floors.

## Controls and customization

- Added optional Player 1 controller support, configurable keyboard/controller bindings and shared-keyboard controls for Players 2–5.
- Save and load named control profiles, clear bindings and confirm overrides when a key is already assigned.
- Added PlayStation controller input support. Physical PlayStation hardware testing is still pending.
- Position HUDs by monitor and corner, including top middle, or drag them freely. Separate multiplayer HUDs can be moved individually.
- Added a master-volume slider.
- Added optional Knuckles screen-edge climbing, including while screen wrapping is enabled.
- Added options to keep bosses after death, let dragged windows push characters, and keep Mania backgrounds after exiting.
- Added **Check for updates…**, with confirmation before installation and preservation of settings, layouts and control profiles.

## Fixes and improvements

- Fixed Sonic’s fastest running animation not updating correctly when toggling Peel-out.
- Corrected facing-dependent movement for supported native enemies.
- Improved carried-character floor collision and pushable-rock screen wrapping.
- Improved right-click menu handling and selecting the intended object for deletion when objects overlap or have transparent gaps.
- Continued performance checks with dense layouts and five roaming characters.


---

# Windows Mania 1.3

This update expands level building with water, animated scenery and more stage objects, alongside smaller game scaling, display options and experimental multiple-boss battles.

## Level building and stage objects

- Added functional water with underwater movement, bubbles, splashes and drowning, including separate surface variants and transparent purple Chemical Plant water.
- Compatible flowers, plants, waterfalls and other scenery now animate.
- Added Chemical Plant objects, including DNA risers, sticky moving platforms, springboards, syringes, tipping platforms and Chemical Ball streams.
- Added harmful blue chemical liquid and bouncy slime, with syringe interactions.
- Added Green Hill zip lines, moving platforms and supported breakable, collapsing and burnable terrain.
- Added Caterkiller Jr. to the enemy selection.
- Added five saved-layout slots, individual slot clearing and Redo.
- Added Delete all tiles without deleting saved layouts, and reorganized the builder menu.

## Debug and random spawns

- Added Debug categories, enemies grouped by zone and on-screen control reminders.
- Added rotation controls for directional objects and faster scrolling when holding selection keys.
- Random spawns now lets you choose eligible variants for each item.
- Added four signpost variants: Finish, Spin only, Airborne bonus and Airborne spin only.

## Display and desktop options

- Added smaller game scaling through Display settings.
- Added a choice of all displays, the primary display or a specific display.
- Fixed stretched gameplay on vertically stacked and portrait monitor layouts.
- Added separate desktop-floor options for each display, allowing death pits.
- Improved respawn placement around built terrain.
- Custom backgrounds fade in with the startup logo and follow movement at the selected game scale.

## Characters and bosses

- Added character-specific exits and an optional buddy exit, enabled by default. The scene fades after the last departing character leaves the screen.
- Buddy switching now uses character-change effects and improved placement.
- Grouped character selection, buddies and buddy settings under Character.
- Added **Multiple bosses (will break things)** for spawning multiple desktop bosses, including different types together. This experimental option starts disabled. Tab-based encounters remain exclusive, and boss rushes remain sequential.

## Performance and usability

- Improved terrain, sprite and boss rendering performance.
- Improved right-click menu responsiveness in crowded scenes.
- Added optional local performance reports for troubleshooting.

Extract into a fresh folder. Copy `DesktopSettings.ini` and `DesktopLevel*.bin` from your previous installation to keep your settings and saved layouts.

If this update seems unstable on your computer, try an [older release](https://github.com/DesktopDash/Windows-Mania/releases).


---

# Windows Mania 1.2

This update expands level building and improves object dragging, enemy behavior, and window layering.

## Level building

- Added **All**, grouping each act's terrain chunks into vertical sections for easier reconstruction.
- Added optional whole-section placement, disabled by default.
- Terrain pieces can overlap. Moving or removing a piece reveals what's underneath.
- Picking up a terrain piece brings it to the front.
- Added a complete Green Hill corkscrew track, with movement and foreground masking.
- Improved caption placement and kept captions above tile previews.

## Objects and enemies

- Fixed springs losing their launch behavior after being dragged.
- Fixed movement problems after moving enemies and other objects, including Grabber's patrol.
- Improved Canista and Woodrow behavior.
- Fixed Woodrow's bomb visibility and added tree and treeless variants with matching bomb positions and behavior.
- Woodrow's tree and remaining bombs now wait one second after his defeat, then fade away.

## Desktop behavior

- Added **Items follow taskbar** and **Behind focused window**, both disabled by default.
- Fixed tiles and other game visuals appearing above menus and game dialogs.
- Sonic's farewell now keeps the scene moving until he leaves the screen, then fades out before closing.

Extract into a fresh folder. Copy your previous `DesktopSettings.ini` into it to keep your settings.

If this update seems unstable on your computer, try an [older release](https://github.com/DesktopDash/Windows-Mania/releases).

---

# Sonic Windows Mania 1.1

## New features

- Debug item captions show the selected item and variant below its preview.
- Random spawns has its own main-menu entry, with separate item, monitor and ring settings, editable batch sizes, item filters, and repeat intervals starting at 0.1 seconds.
- Spawn windows include Create, Apply and Stop controls, plus a menu option to stop all random spawns.
- The main Opponents menu brings together spawning, controller control, cooperation, S monitors and respawn settings.
- Choose what happens to opponents when you die: keep them while you respawn normally (the default), despawn them, or wait for their battle to finish.

## Fixes and improvements

- Increased object capacity and fixed the allocator overwriting live objects while free slots remained. New placed objects stop at 7,680, leaving room for game effects. Very dense scenes may run slowly.
- Fixed invisible monitors in random monitor batches and incorrect variant counts on single-variant debug items.
- Spawn settings open without leaving the right-click menu behind. Switching spawn windows replaces the previous one, and moving the window keeps gameplay and audio running.
- Renamed the application to **Windows Mania.exe** and updated the CMD launcher.

## Download and update

Download **WindowsMania-1.1-win64.zip**, extract it into a fresh folder, and launch **Windows Mania.exe** or **Start Windows Mania.cmd**. To retain your preferences, copy only **DesktopSettings.ini** from your old installation.

**If this update seems unstable on your computer, try an [older release](https://github.com/DesktopDash/Windows-Mania/releases).** Keep your previous installation until you are happy with the update.

A legitimate local Sonic Mania installation on 64-bit Windows is required. Retail game data is not included.

[Watch the gameplay showcase](https://youtu.be/lHt4wFXbRSA)

