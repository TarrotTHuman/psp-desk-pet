## Transparency Note
Built with AI assistance and tested on a physical PSP-1000 running ARK-4.

# Custom Assets Guide

Drop these three PNG files alongside `EBOOT.PBP` on your PSP at `ms0:/PSP/GAME/DeskPet/`:

| File | Dimensions | Format | Description |
| :--- | :--- | :--- | :--- |
| `bg.png` | `480 x 272` | PNG (RGB or RGBA) | Room/desk background drawn full-screen. |
| `pet_sheet.png` | `512 x 256` | PNG (RGBA, transparent) | Frame 1 sprite sheet: 4 columns × 2 rows of `128 x 128` cells. |
| `pet_sheet_2.png` | `512 x 256` | PNG (RGBA, transparent) | Frame 2 sprite sheet: matching 4 × 2 grid for 2-frame animations. |

## Sprite Grid Layout (4 × 2)

| Row | Col 0 | Col 1 | Col 2 | Col 3 |
| :--- | :--- | :--- | :--- | :--- |
| **Top (`y=0`)** | `0`: Idle / Happy | `1`: Idle Blink / Smile | `2`: Gaming | `3`: Music / Dancing |
| **Bottom (`y=128`)** | `4`: Coding / Browsing | `5`: Art / Drawing | `6`: Sleeping | `7`: PC Unreachable |

### Tips for Clean Animations
- Keep every sprite bottom-centered on the same ground line inside its `128 x 128` cell so your character doesn't jump or shrink between frame 1 and frame 2.
- Crisp 2D cel-shaded or vector art downsampled to `512 x 256` tends to look cleaner on the PSP screen than upscaled pixel art.
- This repository intentionally omits copyrighted character sprites so you can drop in your own original mascot or fan-made art.
