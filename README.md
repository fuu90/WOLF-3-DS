# 🐺 Wolf 3D for Nintendo 3DS (NukularKoffee Edition)

<p align="center"><img src="screenshots/logo.png" alt="Wolfenstein 3D" width="320"></p>

<p align="center"><img src="screenshots/hero.png" alt="Wolf 3D running on a 3DS" width="300"></p>

Wolfenstein 3D on your 3DS with extra comforts: gyro aiming, a touch screen status bar, stereo 3D, LED effects and in-app updates.
Based on [Wolf4SDL-3DS by hax0kartik](https://github.com/hax0kartik/wolf4sdl-3ds).

> Made by a designer with help from Claude. Not tested on every console. If something looks wrong, please open an issue.

## 📥 Install

1. Download **`Wolf3D.cia`** from the [latest release](https://github.com/fuu90/wolf4sdl-3ds/releases/latest) and install it with FBI.
2. Copy your own game files (`.WL6` full game or `.WL1` shareware) to `sdmc:/3ds/wolf4sdl/wolf3d/` on the SD card.
3. Start **Wolf 3D** from the Home Menu.

The app does not include the game. If the files are missing, it shows a message that tells you where to put them.

## 🔄 Updating

Choose **Check for Updates** in the main menu. It looks for a newer release on GitHub and installs it. You need Wi-Fi, and the game closes when the update is done.

## ✨ What's new in this edition

**🎮 Controls**
- 🎛️ Pick your own buttons for Open, Fire, Strafe and Turn, with a "Return to default" button.
- 🧭 Gyro aiming: turn the 3DS to turn in the game. X = gyro while held, Y = gyro on/off. Sensitivity from 5% to 100%.
- 🕹️ C-Stick turning (New 3DS) with its own sensitivity.
- ⭕ Circle Pad can move + turn, or move + strafe.
- ⚡ Strafe and turn speed options.
- 🔁 Double-tap L or R for an instant 180° turn (can be switched off).

**🖥️ Screens**
- 👓 Stereo 3D: the gun, status bar and pause message pop out with the 3D slider.
- 📺 Fullscreen view puts the status bar on the touch screen. It turns red when you die, and goes black in menus. Brightness is adjustable.
- 🧹 Cleaner, centred menus, a simpler Sound menu, and save slots that name themselves.
- 🔢 Version number at the bottom right of the main menu.

**💡 Notification LED**
Each effect can be switched off in More Options.

| Event | Light |
| :-- | :-- |
| Hit / death | 🔴 Red flash / stays red |
| Shooting | 🟡 Yellow flash |
| Secret wall opening | 🟣 Purple pulse |
| All secrets found | 🟣 Purple double flash |
| Health pickup / health 100 | 🟢 Green pulse / double flash |
| Ammo pickup / ammo full | 🔵 Blue pulse / double flash |
| Treasure / all treasure | ⚪ White pulse / double flash |

**🗺️ Touch Screen Map and secret hints** (all optional, in More Options)
- Touch Screen Map: a self-revealing map on the touch screen. It shows what you have explored, doors and locked doors, the elevator, and items you have seen (ammo, food, treasure, keys, weapons, dead enemies). Walls you tried to use and secrets you found are marked. In fullscreen view, tap the face to swap between the status bar and the map.
- Hint Preset: Obvious, Normal or Subtle (or Custom). When you start a new game you pick one; you can change it anytime in More Options. Pressing it while it says Custom asks first, because the custom settings are deleted.
- Customise Hints: Visual Difference (secret walls use an alternative picture; many are hand made, the rest are the normal picture with a shifted hue; press SELECT on this row to preview all wall pictures and their alt). Audio Hint On/Off. Audio Plays When: Same Room (a ping from the direction of the secret wall while it is in your room; Volume, How Often and Reach are adjustable) , Vague (a secret within about 7x7 tiles; first ping after a random 1 to 4 seconds, then every 4 seconds) or Very Vague (a much larger area; first ping after a random 4 to 8 seconds, then every 7 seconds). Changing any of these sets the preset to Custom.

<p align="center"><img src="screenshots/secret-tile.webp" width="260" alt="Hand made edits for alternative secret tiles"><br><em>Hand made edits for alternative secret tiles</em></p>

<p align="center"><img src="screenshots/secret-tile-compare.png" width="460" alt="Original secret wall on the left, hand made alternative on the right"><br><em>Left: the normal wall. Right: its hand made alternative, used on the secret wall.</em></p>

**⚙️ More Options** has sub menus for LED Options, Touch Screen Dimming (dimming level and "Dim Only After": from the chosen hour, 5 PM to 12 AM, until 9 AM, by the 3DS clock) and Other Toggles (double-tap 180, gyro only when still).

## 🎮 Default controls

| Button | Action |
| :-: | :-- |
| A | Fire |
| B | Open / use |
| X / Y | Gyro (hold / on-off) |
| L / R | Strafe (double-tap = 180° turn) |
| D-Pad | Move up/down, turn left/right |
| Circle Pad | Move and turn |
| C-Stick | Turn |
| ZL | Run |
| START | Menu (hold 4 seconds to quit) |
| SELECT | Pause |

All of these can be changed in **Options → Controls**.

## 🛠️ Building

Needs devkitPro with `devkitARM`, `libctru`, `citro3d`, `3ds-sdl`, `3ds-curl` and `3ds-mbedtls` (install with `dkp-pacman`). Run `make` in this folder, then pack the result into a `.cia` with `makerom` and `bannertool`.

## 📸 Screenshots

![Main menu](screenshots/menu.png)
![In game: game on the top screen, status bar on the touch screen](screenshots/ingame.jpg)

![Home Menu banner, light theme](screenshots/home-menu-light.jpg)


## 🙏 Credits

Wolf4SDL contributors, hax0kartik (original 3DS port), devkitPro, Keeganatorr (Switch port), Druivensap and DreadKnight (testing). Edition changes by NukularKoffee, built with Claude.

Wolfenstein 3D belongs to id Software.
