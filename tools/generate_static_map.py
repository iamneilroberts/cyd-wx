#!/usr/bin/env python3
"""Generate static map backgrounds for the CYD-WX radar view.

Downloads OSM tiles for z=6 and z=7, converts to byte-swapped RGB565 PROGMEM.

Usage:
    python3 tools/generate_static_map.py [--lat LAT] [--lon LON]
"""

import argparse
import io
import math
import sys
import time
from pathlib import Path

try:
    from PIL import Image, ImageEnhance
except ImportError:
    print("ERROR: Pillow required. Install with: pip3 install Pillow", file=sys.stderr)
    sys.exit(1)

try:
    import requests
except ImportError:
    print("ERROR: requests required. Install with: pip3 install requests", file=sys.stderr)
    sys.exit(1)

TILE_PX = 256
ZOOMS = [6, 7]
TILE_URL = "https://basemaps.cartocdn.com/dark_all/{z}/{x}/{y}.png"
USER_AGENT = "CYD-WX-Static-Map/1.0"


def lat_lon_to_tile(lat, lon, z):
    n = 1 << z
    x = int((lon + 180.0) / 360.0 * n)
    lat_rad = math.radians(lat)
    y = int((1.0 - math.log(math.tan(lat_rad) + 1.0 / math.cos(lat_rad)) / math.pi) / 2.0 * n)
    return x, y


def pixel_in_tile(lat, lon, z, tx, ty):
    n = 1 << z
    lat_rad = math.radians(lat)
    px = ((lon + 180.0) / 360.0 * n * TILE_PX) - tx * TILE_PX
    py = ((1.0 - math.log(math.tan(lat_rad) + 1.0 / math.cos(lat_rad)) / math.pi) / 2.0 * n * TILE_PX) - ty * TILE_PX
    return int(px), int(py)


def download_tile(z, x, y, max_retries=3):
    url = TILE_URL.format(z=z, x=x, y=y)
    for attempt in range(max_retries):
        try:
            resp = requests.get(url, headers={"User-Agent": USER_AGENT}, timeout=10)
            if resp.status_code == 200:
                return Image.open(io.BytesIO(resp.content)).convert("RGB")
            print(f"  HTTP {resp.status_code}, retry {attempt+1}")
        except Exception as e:
            print(f"  Error: {e}, retry {attempt+1}")
        time.sleep(0.5 * (attempt + 1))
    return Image.new("RGB", (TILE_PX, TILE_PX), (0, 0, 0))


def rgb888_to_rgb565_swapped(r, g, b):
    val = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    return ((val & 0xFF) << 8) | ((val >> 8) & 0xFF)


def generate_maps(lat, lon, output_path):
    with open(output_path, "w") as f:
        f.write(f"// Auto-generated static map backgrounds for ({lat}, {lon})\n")
        f.write(f"// Tile source: CartoDB dark_nolabels\n")
        f.write(f"#pragma once\n")
        f.write(f"#include <stdint.h>\n\n")
        f.write(f"#define STATIC_MAP_W {TILE_PX}\n")
        f.write(f"#define STATIC_MAP_H {TILE_PX}\n\n")

        for z in ZOOMS:
            tx, ty = lat_lon_to_tile(lat, lon, z)
            hx, hy = pixel_in_tile(lat, lon, z, tx, ty)
            print(f"\nZoom {z}: tile ({tx},{ty}), home pixel ({hx},{hy})")

            tile_img = download_tile(z, tx, ty)
            pixels = list(tile_img.getdata())
            total = TILE_PX * TILE_PX
            varname = f"static_map_z{z}"

            f.write(f"// z={z} tile ({tx},{ty}), home at pixel ({hx},{hy})\n")
            f.write(f"#define HOME_TILE_X_Z{z} {hx}\n")
            f.write(f"#define HOME_TILE_Y_Z{z} {hy}\n")
            f.write(f"static const uint16_t {varname}[{total}] PROGMEM = {{\n")
            for row in range(TILE_PX):
                vals = []
                for col in range(TILE_PX):
                    r, g, b = pixels[row * TILE_PX + col]
                    vals.append(f"0x{rgb888_to_rgb565_swapped(r, g, b):04x}")
                f.write(f"    {', '.join(vals)},\n")
            f.write(f"}};\n\n")

            print(f"  {total * 2} bytes ({total * 2 / 1024:.0f} KB)")

    print(f"\nWritten to: {output_path}")


def parse_config_h(config_path):
    lat, lon = None, None
    with open(config_path) as f:
        for line in f:
            if "#define HOME_LAT" in line:
                lat = float(line.split()[-1].rstrip("f"))
            elif "#define HOME_LON" in line:
                lon = float(line.split()[-1].rstrip("f"))
    if lat is None or lon is None:
        raise ValueError(f"Could not find HOME_LAT/HOME_LON in {config_path}")
    return lat, lon


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--lat", type=float)
    parser.add_argument("--lon", type=float)
    parser.add_argument("--output", type=str, default=None)
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parent.parent
    if args.lat is None or args.lon is None:
        lat, lon = parse_config_h(str(repo_root / "src" / "config.h"))
        if args.lat: lat = args.lat
        if args.lon: lon = args.lon
        print(f"Using location from config.h: ({lat}, {lon})")
    else:
        lat, lon = args.lat, args.lon

    output = args.output or str(repo_root / "src" / "ui" / "static_map_data.h")
    generate_maps(lat, lon, output)


if __name__ == "__main__":
    main()
