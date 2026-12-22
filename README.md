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
- 🧭 Gyro is already on when a game starts; your gyro button still switches it off and on.
- 🕹️ C-Stick turning (New 3DS) with its own sensitivity. On an Old 3DS the C-Stick setting is hidden.
- ⭕ Circle Pad can move + strafe (the default) or move + turn. Push it all the way to run.
- ⚡ Strafe and turn speed options.
- 🔁 Double-tap L or R for an instant 180° turn (can be switched off).
- 🎚️ Controls has its own list: Bindings (its own sub menu), gyro and C-Stick sensitivity, Circle Pad, strafe and turn speed, 180° turn, and "Gyro Only When Still".

**🖥️ Screens**
- 👓 Stereo 3D: the gun, status bar and pause message pop out with the 3D slider.
- 📺 Fullscreen view puts the status bar on the touch screen. It turns red when you die, and goes black in menus. Brightness is adjustable.
- 🔴 In the menus the top screen shows the Wolfenstein 3-DS logo, which pops out in 3D with the 3D slider, and the version number in the lower right corner. The menu itself (title, black line and red box with the rows) is on the touch screen, centred. (The Change View screen still shows the game on the top screen.) On the difficulty and hints screens the top screen shows the big face with its title below it, and the choices and their description are on the touch screen. On the map screen the top screen shows a real example of the chosen map. Touch works the same everywhere: the row under your finger lights up, and lifting your finger chooses it (on the On/Off screens touching a row selects it, and touching its switch flips it). The Sound menu (Sound Effects, Music, Wallpressing Sound) and LED Options are On/Off screens: one row per setting with a label on the left and one switch on the right: grey = Off, yellow = On. Touch a button to set it, or use the D-Pad (left = Off, right = On) or A. The difficulty, hints and map screens are centred, with bigger, more spaced rows and the same side padding on the list box, the description box and the note under them. The Controls list has the two switches (180 turn, Gyro Only When Still) right in the list, with roomier rows and a small title. Controls > Gyro holds Sensitivity, Only When Still and Calibrate (lay the 3DS flat; it measures the gyro at rest so the view stops drifting). The Difficulty, Hints and Map screens match: a centred title, the list box, and a description box below it (with a faint reminder at its bottom).
- 🧹 Cleaner, centred menus, a simpler Sound menu, and save slots that name themselves.
- 📂 **Game** menu: Load Game, New Game (Save Game when no game is running) on the left, the 10 save slots on the right.
- ⏹️ **End Game** is on the main menu while a game is running, as the last yellow entry.
- 🎮 While a game runs, the main menu shows the game's name in yellow, then a box with this game's rows (Back to Game, Hints, Map, Save Game, End Game), then a separate box with everything else (no High Scores and no Check for Updates while a game runs).
- 🏆 High Scores comes after More Options, and new scores are named like save games.
- ⌨️ The 3DS keyboard opens when you save a game or get a high score, with the name already filled in.
- 👆 In the first screens (intro, title) a tap on the touch screen counts as A.
- ↩️ B goes back one menu everywhere, including the new game steps (episode, difficulty, hints, map).

**💡 Notification LED**
Each effect can be switched off in More Options. When something reaches 100% the flash is long, a short pause, then long again.

| Event | Light |
| :-- | :-- |
| Hit / death | 🔴 Red flash / stays red |
| Shooting | 🟡 Yellow flash |
| Secret wall opening | 🟣 Purple pulse |
| All secrets found | 🟣 Purple double flash |
| Health pickup / health 100 | 🟢 Green pulse / double flash |
| Ammo pickup / ammo full | 🔵 Blue pulse / double flash |
| Treasure / all treasure | ⚪ White pulse / double flash |

**🗺️ Touch Screen Map**
- A self-revealing map on the touch screen. You are a bright white triangle that points exactly the way you look, moves smoothly and flashes so it is easy to see. (you choose it on a "Do you want a map?" screen with a small preview of the map on the touch screen after the hints when you start a new game; in a game, change it in the Map entry of the main menu. Three choices: **Full Map** (the whole level, filling in as you explore), **Zoomed In Map** (only the area around you, you are always in the middle and always facing up: helps a little, not too much) and **No Map** (the original game). The original game has no map, and playing without one is a valid way to test your memory and navigation). It shows what you have explored, doors and locked doors, the elevator, and items you have seen (ammo, food, treasure, keys, weapons, dead enemies). Walls you tried to use and secrets you found are marked. In fullscreen view, tap the face to swap between the status bar and the map.

**🕵️ Secret hints**
You pick a hint preset right after the difficulty when you start a new game (B goes back). During a game you can change it with the **Hints** entry of the main menu. Each preset has a face from the difficulty screen and a short description.
- **I'm a Moron:** picture hint, plus a ping from the direction of a secret in the general area (at most 2 rooms away, within about 15x15 tiles). It repeats, and it starts once you are in the secret's room.
- **Look Closely, Listen Later** (the default): picture hint, plus ONE very faint ping with no direction, when you are in the general area (at most 2 rooms away, within about 31x31 tiles), after a random 10 to 20 seconds. It never repeats.
- **Just Listen:** no picture. A very faint ping with no direction in the general area (at most 2 rooms away, within about 31x31 tiles), first after a random 6 to 9 seconds, then every 15 seconds.
- **Just Look:** picture hint only, silent.
- **OG:** no picture, no sounds.

More about the hints:
- The picture hint: secret walls use an alternative picture (many are hand made, the rest are the normal picture with a shifted hue). When a secret wall starts to slide it switches between the alternative picture and the real one a few times, then stays on the real picture.
- Pings get quieter with distance: full volume in your room, 60% one room away, 30% two rooms away. A secret very far away inside a huge room counts as one or two rooms further.
- In the default preset every ping also lights up, on the Touch Screen Map, all the tiles the secret could be near (up to 2 rooms away) by flashing 3 times.
- Every sound hint stays silent until you have entered the secret's room. A ping only comes from a secret that is at most 2 rooms away (rooms are closed by doors), never from one that is only close through walls.
- A custom hint mix and a "Desperate Search" delay exist in the code but are hidden from the menus.

<p align="center"><img src="screenshots/secret-tile.webp" width="260" alt="Hand made edits for alternative secret tiles"><br><em>Hand made edits for alternative secret tiles</em></p>

<p align="center"><img src="screenshots/secret-tile-compare.png" width="460" alt="Original secret wall on the left, hand made alternative on the right"><br><em>Left: the normal wall. Right: its hand made alternative, used on the secret wall.</em></p>

**⚙️ More Options** has LED Options, Touch Screen Dimming (dimming level and "Dim Only After": from the chosen hour, 5 PM to 12 AM, until 9 AM, by the 3DS clock) and Change View. Each row shows a short description of what it does.

The LED flash for "all found" (100%) is long, a short pause, then long again.

## ⚙️ Defaults on a fresh install

Fullscreen view, Touch Screen Map on, touch screen brightness 70% (dimmed after 8 PM), gyro on at 20% and only while standing still, Circle Pad moves and strafes, L and R turn, hint preset Look Closely, Listen Later.

## 🎮 Default controls

| Button | Action |
| :-: | :-- |
| A | Fire |
| B | Open / use |
| X / Y | Gyro (hold / on-off) |
| L / R | Turn (double-tap = 180° turn) |
| D-Pad | Move up/down, strafe left/right |
| Circle Pad | Move and strafe (all the way: run) |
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
