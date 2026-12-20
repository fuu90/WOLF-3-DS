# 🐺 Wolf 3D for Nintendo 3DS (NukularKoffee Edition)

Wolfenstein 3D on your 3DS, with a bunch of extra comforts. 🎮
Based on [Wolf4SDL-3DS by hax0kartik](https://github.com/hax0kartik/wolf4sdl-3ds).

> ⚠️ Made by a designer, not a pro programmer, with help from Claude. Not every feature has been tested on every console. If something looks wrong, please open an issue. 🙏

---

## 📦 How to install (easy version)

1. 📥 Download **`Wolf3D.cia`** from the [Releases page](https://github.com/fuu90/wolf4sdl-3ds/releases/latest).
2. 💾 Copy it to your 3DS SD card and install it with **FBI**. A "Wolf 3D" icon shows up on your Home Menu.
3. 🗂️ **Add the game files.** This app is only the engine. You need your own copy of the game:
   - On the SD card, open the folder `3ds` → `wolf4sdl` → `wolf3d` (make the folders if they don't exist).
   - Copy your game files in there. They end in **`.WL6`** (full game) or **`.WL1`** (free shareware version), for example `VSWAP.WL6`, `MAPHEAD.WL6`, `GAMEMAPS.WL6`, `AUDIOHED.WL6`, `AUDIOT.WL6`, `VGAHEAD.WL6`, `VGAGRAPH.WL6`, `VGADICT.WL6`.
4. ▶️ Start the game from the Home Menu.

💡 No game files? No problem. The game shows a friendly message on the top screen that tells you exactly what to do.

---

## ✨ What's new in this edition

### 🖥️ Looks and screens
- 🕶️ **Simple stereo 3D.** Turn the 3D slider up and the gun, the status bar and the pause message pop out of the screen.
- 📱 **Fullscreen mode with the status bar on the touch screen.** Health, ammo, face and weapons are shown on the bottom screen, so the top screen is all game.
- 🔆 **Touch Screen Brightness** option in More Options (100% down to 20%).
- 🔴 **The touch screen turns red when you die**, and stays black in menus.
- 🔫 **Gun drawn above the status bar**, and a tidy pause message in the middle of the screen.
- 🧹 **Cleaner menus.** Reordered main menu (Load, New, Save, End game first), a simpler Sound menu, and centred text and boxes.
- 💾 **Save slots name themselves.** No more typing names.
- 📺 **Fullscreen boot and credit screens.**

### 🎮 Controls
- 🕹️ **Your own Controls menu.** Pick the buttons for Open, Fire, Strafe and Turn, with a "Return to default" button. If you pick a button that's already used, it offers to swap them.
- 🧭 **Gyro aiming!** Turn the whole 3DS left and right to turn in the game.
  - **X** = gyro while you hold it (default)
  - **Y** = gyro on/off switch (default)
  - Choose your own buttons and a **Gyro Sensitivity** (50% to 200%).
- 🎯 **C-Stick support** (New 3DS): push left or right to turn, with its own **C-Stick Sensitivity**.
- ⚙️ **Circle Pad choice:** Move + Turn, or Move + Strafe.
- 🏃 **Strafe Speed and Turn Speed** options (50% to 200%).
- 🔄 **Double-tap L or R** for an instant 180° turn. You can switch it off in More Options if you hit it by accident.
- ⏱️ **Hold START for 4 seconds** to quit the game right away. Tap START to open and close the menu.

### 🧱 Wallpressing
- 🚪 **Automatic Wallpressing** option: stand at a wall and the game opens things for you.
- 🔊 **Wallpressing Sound** has its own switch in the Sound menu, and a quieter wall sound.

### 💡 Notification LED (the little light on your 3DS)
The light now reacts to what's happening. Each one has its own On/Off switch in **More Options**.

| Event | Light |
| :-- | :-- |
| 🩸 You get hit | Red flash. Stays red when you die. |
| 🔫 You shoot | Quick yellow flash |
| 🚪 Secret wall is opening | Purple pulse while it moves |
| 🟣 Found every secret in the level | Purple double flash |
| ❤️ You pick up health | Green pulse |
| 💚 Health is at 100 | Green double flash |
| 🔹 You pick up ammo | Blue pulse |
| 💙 Ammo is full | Blue double flash |
| 💎 You pick up treasure | White pulse |
| 🤍 Found every treasure in the level | White double flash |

### 🏷️ Home Menu
- 🎬 **Custom 3D banner** with sound and a custom icon.
- 🆔 App name "Wolf 3D", author "NukularKoffee", version 1.1.4.

---

## 🕹️ Default controls

| Button | What it does |
| :-: | :-- |
| 🅰️ A | Fire |
| 🅱️ B | Open doors / use |
| ✖️ X | Gyro aim (hold) |
| 🇾 Y | Gyro aim (on/off) |
| L / R | Strafe left / right (double-tap = 180° turn) |
| D-Pad | Turn left / right and move |
| Circle Pad | Move and turn |
| ZL | Run |
| START | Open / close the menu (hold 4 seconds to quit) |
| SELECT | Pause |

You can change most of these in **Options → Controls**.

---

## 🛠️ Building it yourself

Needs devkitPro with `devkitARM`, `libctru`, `citro3d` and the 3DS port of SDL 1.2 (`3ds-sdl`). Install them with `dkp-pacman`, then run `make` in this folder. The `.cia` is made from the result with `makerom` and `bannertool`.

---

## 🖼️ Screenshots

![Screenshot1](screenshots/screenshot.png)
![Screenshot2](screenshots/ingame.png)

---

## 🙌 Credits
- All Wolf4SDL contributors
- hax0kartik for the original 3DS port
- devkitPro
- Keeganatorr for the Wolf4SDL Switch port
- Druivensap and DreadKnight for testing the original port
- NukularKoffee Edition changes by NukularKoffee, built with Claude

Wolfenstein 3D belongs to id Software. This app does **not** include the game files. 🚫
