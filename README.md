# PSP Desk Pet

PSP Desk Pet is a PSP homebrew app that mirrors the activity of a Windows PC.
The Windows server detects the active app, idle time, unread Discord badge, and
weather, then the PSP displays the matching pet pose and HUD.

Built with AI assistance and tested on a physical PSP-1000 running ARK-4.

## What You Need

- A PSP with custom firmware/homebrew support, such as ARK-4
- A Windows PC for the activity server
- The PSP and PC connected to the same Wi-Fi network
- A Memory Stick for the PSP application and assets
- An internet connection on the PC for weather data

Optional for building the app from source:

- Linux or WSL
- PSP SDK toolchain and PSPLINK-compatible build tools
- `psp-pkg-config`, SDL2, and SDL2_image for PSP

## Quick Start

1. Start the Windows server.
2. Find the PC's IPv4 address from the server output.
3. Replace `PC_IP` in `main.c` with that address.
4. Build `EBOOT.PBP`.
5. Copy `EBOOT.PBP` and the PNG assets to
   `ms0:/PSP/GAME/DeskPet/`.
6. Connect the PSP to the same Wi-Fi network and start the app.

## 1. Set Up the Windows Server

The server is Windows-only because it reads Windows active-window titles and
idle input time.

From PowerShell, in the repository directory:

```powershell
py -m venv .venv
.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
py desk_pet_server.py
```

Keep this terminal open while using the PSP. The server listens on TCP port
`8765`. It prints URLs such as:

```text
LAN (Wi-Fi): http://192.168.1.42:8765
```

The first IP listed is usually the address to use. If the PC has multiple
network adapters, use the address for the adapter currently connected to the
same network as the PSP.

Test the server from a browser or PowerShell:

```powershell
Invoke-RestMethod http://192.168.1.42:8765
```

Example output:

```json
{
  "state": "coding",
  "app": "Visual Studio Code",
  "weather": "72F Clear",
  "discord": 0,
  "idle": 12
}
```

If another process already uses port `8765`, change `PORT` in
`desk_pet_server.py` and the matching `PC_PORT` in `main.c`.

### Customize the Server

Open `desk_pet_server.py` and adjust these values near the top:

```python
LAT, LON = 40.7128, -74.0060  # Your latitude and longitude
TEMP_UNIT = "fahrenheit"       # "fahrenheit" or "celsius"
IDLE_SECONDS_THRESHOLD = 180   # 3 minutes before sleeping
```

The weather is provided by Open-Meteo and does not require an API key. The
keywords under `APP_RULES` determine which pet pose is used for an application.
Add window-title keywords for programs you use, for example:

```python
"gaming": ["steam", "your-game-name"],
"coding": ["vscode", "pycharm"],
```

The Discord unread badge is detected from Discord window titles. Discord must
be running for this status to be reported.

### Windows Firewall

If the PSP cannot reach the PC, allow Python through the Windows Defender
Firewall for private networks:

1. Open **Windows Security**.
2. Open **Firewall & network protection**.
3. Select **Allow an app through firewall**.
4. Allow `Python` on **Private** networks.

Alternatively, create an inbound rule for TCP port `8765`. Do not expose this
server to the public internet.

## 2. Configure the PSP

Set the PC address in `main.c`:

```c
#define PC_IP   "192.168.1.42"
#define PC_PORT 8765
```

Use the LAN IPv4 address printed by `desk_pet_server.py`, not `127.0.0.1`,
`localhost`, or the address of the internet-facing router. If the Wi-Fi network
uses DHCP and the PC address changes, update `PC_IP` and rebuild.

## 3. Build `EBOOT.PBP`

The simplest Windows setup is Ubuntu on WSL with the prebuilt PSPDEV toolchain;
Docker is not required. Run the following in the Ubuntu terminal (not
PowerShell). These commands are for Ubuntu 24.04 on an x86-64 PC; for a
different OS or architecture, choose the matching archive on the
[PSPDEV releases page](https://github.com/pspdev/pspdev/releases).

1. Install the host tools and libraries:

   ```bash
   sudo apt update
   sudo apt install -y build-essential pkgconf libmpc3
   ```

2. Download and unpack PSPDEV in your Linux home directory:

   ```bash
   cd ~
   wget https://github.com/pspdev/pspdev/releases/latest/download/pspdev-ubuntu-latest-x86_64.tar.gz
   tar -xzf pspdev-ubuntu-latest-x86_64.tar.gz
   ```

3. Add PSPDEV to your shell environment. Run this once to persist the settings,
   then reload them:

   ```bash
   echo 'export PSPDEV="$HOME/pspdev"' >> ~/.bashrc
   echo 'export PATH="$PSPDEV/bin:$PATH"' >> ~/.bashrc
   source ~/.bashrc
   ```

4. Install the PSP SDL libraries required by this project:

   ```bash
   psp-pacman -Sy
   psp-pacman -S sdl2 sdl2-image
   ```

5. In Ubuntu, change to the directory containing this repository, then verify
   the SDK and libraries and build:

   ```bash
   cd /mnt/c/path/to/psp-desk-pet
   psp-config --pspsdk-path
   psp-pkg-config --cflags SDL2_image sdl2
   psp-pkg-config --libs SDL2_image sdl2
   make clean
   make
   ```

   For example, `C:\psp-desk-pet` in Windows is `/mnt/c/psp-desk-pet` in WSL.
   Keep the repository in a path you can access from Ubuntu.

The build produces `EBOOT.PBP`. If you prefer to build the toolchain from
source, follow the [PSPDEV installation instructions](https://github.com/pspdev/pspdev#installation-from-source).
If a command is missing, check that `PSPDEV` points to the extracted directory,
`PSPDEV/bin` is on `PATH`, and both SDL packages installed successfully. If
`psp-gcc` reports that `libmpc.so.3` is missing, install it with
`sudo apt install libmpc3`.

## 4. Install on the PSP

Create this folder on the Memory Stick:

```text
ms0:/PSP/GAME/DeskPet/
```

Copy these files into that folder:

```text
EBOOT.PBP
bg.png
pet_sheet.png
pet_sheet_2.png
```

The PNG files are optional. If they are not present, the app will still run,
but the selected background or sprite will not display. The project does not
include copyrighted character sprites or the default PNG assets.

Then run **Desk Pet** from the PSP XMB under **Game**.

## 5. First Launch

1. Start `desk_pet_server.py` on the PC.
2. Make sure both devices are on the same LAN.
3. Launch the app on the PSP.
4. Approve the PSP Wi-Fi connection if prompted.
5. If the PC is unreachable, the pet shows the "PC Unreachable" pose.

The app polls the server approximately every three seconds. Status changes
may take a few seconds to appear.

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
