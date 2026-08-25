# 🎾 Tennis vs Zombies — Miyoo Mini Port

<div align="center">

![Tennis vs Zombies Cover](output/Imgs/TennisVsZombies.png)

[![Platform](https://img.shields.io/badge/Platform-Miyoo%20Mini%20%2F%20OnionOS-red?style=for-the-badge&logo=linux)](https://github.com/gutospinelli)
[![Language](https://img.shields.io/badge/Language-C99%20%2F%20SDL1.2-blue?style=for-the-badge&logo=c)](https://github.com/gutospinelli)
[![FPS](https://img.shields.io/badge/Performance-60%20FPS%20Native-brightgreen?style=for-the-badge)](https://github.com/gutospinelli)
[![License](https://img.shields.io/badge/License-MIT%20%2B%20Assets%20Copyright-orange?style=for-the-badge)](LICENSE)

*An original action arcade survival tennis game developed from scratch, now ported natively to the **Miyoo Mini / Miyoo Mini Plus** running OnionOS!*

[🎮 **Download Ready-to-Play ZIP (v1.0.0)**](https://github.com/gutospinelli/TennisVsZombies-MiyooMini/releases) • [☕ **Support on Ko-fi**](https://ko-fi.com/gutospinelli) • [❤️ **Buy Me a Coffee**](https://buymeacoffee.com/gutospinelli)

</div>

---

## 📖 About the Game

**Tennis vs Zombies** is a fast-paced survival arcade game where tennis meets the zombie apocalypse. Serve, smash, and slice your way through relentless zombie hordes across iconic tennis courts around the world, taking down legendary tennis zombie bosses!

Originally created by **Guto Spinelli** for iOS, this project is a **100% native standalone port written in pure C with hardware-accelerated SDL 1.2**, delivering silky-smooth **60 FPS** on the SigmaStar Cortex-A7 hardware with zero emulator overhead.

---

## ✨ Features

- 🎵 **Original Studio Soundtracks**: 4 full-length original studio music tracks streamed in high-fidelity 44.1kHz stereo with endless seamless loops.
- 🎤 **Real-Time Synchronized Lyrics (Karaoke Node)**: Interactive lyrics that dance and sync live to the music during gameplay!
- 🎾 **Iconic Tennis Special Moves**: Unleash signatures like the *Federer Tweener*, *Wawrinka One-Handed Backhand (OHBH)*, *Del Potro Thunder Forehand*, *Sampras Dunk Smash*, and *Nadal Lasso Whip*!
- 🧟 **8 Legendary Boss Encounters**: Battle tennis titans including *Fed-Eater*, *Rafa The Bull*, *Djoker*, *Stan The Man*, and *Pistol Pete*.
- 🏟️ **8 Grand Slam Courts**: Play across authentic surfaces: Wimbledon Grass, Roland Garros Clay, US Open Blue Hard Court, and Tokyo Night Arena.
- 🌙 **Day-to-Night Ambient Lighting**: Real-time dynamic court dimming and dusk transitions as matches progress.
- ⚡ **Zero Emulation Lag**: 100% Native ARMv7 Linux executable running locked at 60 FPS on OnionOS.

---

## 🕹️ Controls (Miyoo Mini)

| Button | Action |
| :--- | :--- |
| **D-Pad** | Move Player in 360° across the full court |
| **A / (B)** | Primary Forehand / Tennis Strike |
| **X** | Special Tennis Power Shot / Skill |
| **L1 / R1** | Switch Active Tennis Racket / Skill |
| **START** | Pause Game / Start Match |
| **SELECT** | Menu Navigation |
| **MENU (Center)** | Clean Exit back to OnionOS Main Menu |
| **SELECT + START** | Universal Quick Exit Shortcut |

---

## 📦 Quick Installation Guide (Miyoo Mini / OnionOS)

1. Download **[`TennisVsZombies_MiyooMini_v1.0.0.zip`](https://github.com/gutospinelli/TennisVsZombies-MiyooMini/releases)** from the [Releases](https://github.com/gutospinelli/TennisVsZombies-MiyooMini/releases) tab.
2. Connect your Miyoo Mini MicroSD card to your computer.
3. **Extract the ZIP file directly onto the root of your MicroSD card** (it will automatically place files in `Roms/PORTS/`):
   ```
   SD_CARD/
   └── Roms/
       └── PORTS/
           ├── Tennis Vs Zombies.port
           ├── Imgs/
           │   └── Tennis Vs Zombies.png
           ├── Shortcuts/
           │   └── Action/
           │       └── Tennis Vs Zombies.port
           └── Games/
               └── TennisVsZombies/
                   ├── TennisVsZombies
                   ├── launch.sh
                   ├── icon.png
                   └── assets/
   ```
4. Insert the SD card back into your Miyoo Mini, open **PORTS** (or **PORTS ➔ Action**), and enjoy!

---

## ☕ Support the Developer

This game was independently created with countless hours invested in game design, original music composition, pixel art, sound engineering, and bare-metal engine optimization.

If you enjoyed playing **Tennis vs Zombies** on your handheld and want to support indie development:

- ☕ **Buy Me a Coffee**: [buymeacoffee.com/gutospinelli](https://buymeacoffee.com/gutospinelli)
- 💜 **Ko-fi**: [ko-fi.com/gutospinelli](https://ko-fi.com/gutospinelli)
- 💳 **PayPal**: `guto.spinelli@gmail.com` *(or your PayPal.me link)*
- 🌐 **International / Wise / Nomad**: Available on request / GitHub Sponsors

Every contribution helps fund future updates, new courts, and more ports for the retro gaming community!

---

## 🛠️ Building from Source

To compile the native Miyoo Mini binary on macOS/Linux using LLVM:

```bash
# Clone the repository
git clone https://github.com/gutospinelli/TennisVsZombies-MiyooMini.git
cd TennisVsZombies-MiyooMini

# Build the native ARMv7 executable
make all
```

---

## 📄 License & Copyright

- **Source Code**: Released under the **[MIT License](LICENSE)**. Feel free to study, modify, and contribute!
- **Original Music, Audio & Artwork**: Copyright © 2026 **Guto Spinelli**. All Rights Reserved. (Permitted for free personal play and non-commercial handheld distribution).

---

<div align="center">
Made with ❤️ for the retro handheld community by <b>Guto Spinelli</b>.
</div>
