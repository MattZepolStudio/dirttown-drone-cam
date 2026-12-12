# Changelog

## 1.4.2

- **Change the drone's keys and buttons in the game's settings.** A new **DRONE** section in *Settings → Controls*, right after PHOTO MODE, in the same style as the game's sections. Click a binding, then press a key or a controller button (or a combination, like L3 + R3). Esc cancels, Delete clears, and the round arrow restores the default. Your choices are saved in `%APPDATA%\Dirt Town\drone_cam.ini`. Like the game's sections, DRONE hides when the SHOWING filter is set to a machine.
- The DRONE panel of the camera shows your own keys.
- Fix: the mod could refuse to load ("HookCall … another build of the game?") when both loaders run together through a chain loader. It now hooks on top of the other loader.

## 1.4.1

- Works with the Dirt Town update of December 2026 (Steam build **27290801**), and still with 27184849.
- **Stabilized ↔ FPV is now F3** (was F6): F6 opens the MODS menu of RaresKeY's loader.
- Needs RaresKeY's loader v0.6.9 or later, or veilednet's Dirt Town Mod Loader v2.4.0 or later.

## 1.4.0

- **Photos from the drone.** RB (controller) or P (keyboard) saves the drone's view as a game photo in `Pictures\Dirt Town`, with the game's own file name.
- The camera isn't raised, so the character doesn't move and there's no shutter effect. A game notification ("Drone photo saved") confirms each photo, and the new PHOTO row of the DRONE panel turns green for a moment.
- LB and RB no longer switch tools while the drone flies.
- If you raise the camera by hand during the flight (right mouse button), the view now stays on the drone.

## 1.3.0

- Also works with veilednet's **Dirt Town Mod Loader** 2.0.3 or later, through its `HookCall` API. Drop the `-DirtTownModLoader.zip` into `Dirt Town\mods\`.
- The release now has one zip per loader. The drone itself doesn't change.

## 1.2.1 — first public release

For Dirt Town Steam build 27184849, with RaresKeY mod loader v0.4.0 or later.

- Camera drone launched from the camera tool (F7 / L3+R3).
- Realistic flight physics. Stabilized mode (camera drone, with wind and position hold) and FPV acro mode (F6 / View).
- DRONE panel in the game's tool-panel style, with green status rows. Text in 14 languages, following the game language.
- Keyboard (default walk keys, Space, Ctrl) and Xbox controller support. The character is locked while the drone flies.
- H / D-pad up toggles the game's HUD. If the HUD was hidden during the flight, it comes back on landing.
- Ground clamp: the drone never goes below the terrain.
