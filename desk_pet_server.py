import ctypes
import json
import re
import socket
import time
import urllib.request
from http.server import BaseHTTPRequestHandler, HTTPServer

import psutil
import pygetwindow as gw

# Customize these keyword rules to match the apps and games you use on Windows
APP_RULES = {
    "gaming": [
        "steam", "minecraft", "roblox", "retroarch", "ppsspp",
        "osu!", "djmax", "vrchat", "game", "emulator"
    ],
    "art": [
        "blender", "photoshop", "krita", "clip studio", "aseprite",
        "gimp", "corel painter", "paint", "illustrator", "inkscape"
    ],
    "coding": [
        "vscode", "visual studio", "pycharm", "intellij", "unity",
        "powershell", "windowsterminal", "terminal", "cmd", "ubuntu", "wsl", "code"
    ],
    "music": [
        "spotify", "youtube music", "apple music", "itunes",
        "vlc", "media player", "foobar2000"
    ],
    "browsing": [
        "google chrome", "chrome", "firefox", "edge", "brave",
        "discord", "slack", "outlook", "thunderbird"
    ],
}

# Set your city's latitude & longitude for Open-Meteo (free, no API key required)
LAT, LON = 40.7128, -74.0060  # Example: New York, NY
TEMP_UNIT = "fahrenheit"      # "fahrenheit" or "celsius"
WEATHER_CACHE_SEC = 900       # 15 minutes
IDLE_SECONDS_THRESHOLD = 180  # 3 minutes before sleeping pose
PORT = 8765

_weather_cache = {"text": "--", "ts": 0.0}

WMO_CODES = {
    0: "Clear", 1: "Clear", 2: "Partly Cloudy", 3: "Cloudy",
    45: "Fog", 48: "Fog", 51: "Drizzle", 53: "Drizzle", 55: "Drizzle",
    61: "Rain", 63: "Rain", 65: "Heavy Rain", 80: "Showers",
    95: "Storm", 96: "Storm", 99: "Storm",
}


class LASTINPUTINFO(ctypes.Structure):
    _fields_ = [("cbSize", ctypes.c_uint), ("dwTime", ctypes.c_uint)]


def get_idle_seconds() -> float:
    lii = LASTINPUTINFO()
    lii.cbSize = ctypes.sizeof(LASTINPUTINFO)
    ctypes.windll.user32.GetLastInputInfo(ctypes.byref(lii))
    return (ctypes.windll.kernel32.GetTickCount() - lii.dwTime) / 1000.0


def get_weather() -> str:
    now = time.time()
    if now - _weather_cache["ts"] < WEATHER_CACHE_SEC:
        return _weather_cache["text"]
    try:
        unit_suffix = "F" if TEMP_UNIT == "fahrenheit" else "C"
        url = (
            f"https://api.open-meteo.com/v1/forecast?latitude={LAT}&longitude={LON}"
            f"&current=temperature_2m,weather_code&temperature_unit={TEMP_UNIT}"
        )
        with urllib.request.urlopen(url, timeout=3) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        temp = round(data["current"]["temperature_2m"])
        code = int(data["current"]["weather_code"])
        desc = WMO_CODES.get(code, "Clear")
        _weather_cache["text"] = f"{temp}{unit_suffix} {desc}"
        _weather_cache["ts"] = now
    except Exception:
        pass
    return _weather_cache["text"]


def check_discord_unread() -> int:
    for title in gw.getAllTitles():
        if "discord" in title.lower():
            m = re.search(r"\((\d+)\)", title)
            if m:
                return int(m.group(1))
            if title.strip().startswith("•") or title.strip().startswith("*"):
                return 1
    return 0


def detect_state() -> dict:
    idle = get_idle_seconds()
    discord_unread = check_discord_unread()
    weather = get_weather()

    if idle >= IDLE_SECONDS_THRESHOLD:
        return {
            "state": "sleeping",
            "app": "Away",
            "weather": weather,
            "discord": discord_unread,
            "idle": int(idle),
        }

    win = gw.getActiveWindow()
    raw_title = win.title.strip() if win and win.title else ""
    title_low = raw_title.lower()

    for state, keywords in APP_RULES.items():
        if any(k in title_low for k in keywords):
            short_app = raw_title.split(" - ")[-1][:28] if " - " in raw_title else raw_title[:28]
            return {
                "state": state,
                "app": short_app or state,
                "weather": weather,
                "discord": discord_unread,
                "idle": int(idle),
            }

    return {
        "state": "idle_awake",
        "app": raw_title[:28] or "Desktop",
        "weather": weather,
        "discord": discord_unread,
        "idle": int(idle),
    }


def get_lan_ips() -> list[tuple[str, str]]:
    ips = []
    for iface, addrs in psutil.net_if_addrs().items():
        for addr in addrs:
            if addr.family == socket.AF_INET and not addr.address.startswith("127."):
                ips.append((iface, addr.address))
    return ips


class PetHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        data = detect_state()
        payload = json.dumps(data).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def log_message(self, format, *args):
        pass


if __name__ == "__main__":
    print("PSP Desk Pet Server running!")
    for iface, ip in get_lan_ips():
        print(f"  LAN ({iface}): http://{ip}:{PORT}")
    print("Press Ctrl+C to stop.")
    HTTPServer(("0.0.0.0", PORT), PetHandler).serve_forever()
