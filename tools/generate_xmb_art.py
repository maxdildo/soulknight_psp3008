#!/usr/bin/env python3
"""soulknight_psp3008/tools/generate_xmb_art.py
Генератор фирменного оформления для меню PSP (XMB):
- ICON0.PNG (144x80 с закругленными углами)
- PIC1.PNG (480x272 фоновый арт с логотипом)
- SND0.AT3 заглушка (метаданные для MP3-трека)
"""

import os
import sys
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

# ============================================================================
# PSP XMB Configuration
# ============================================================================
PSP_ICON_SIZE = (144, 80)     # ICON0 size
PSP_SCREEN_SIZE = (480, 272)  # PIC1 size
OUTPUT_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "src", "gfx", "data")

ASSETS_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "assets")
os.makedirs(OUTPUT_DIR, exist_ok=True)
os.makedirs(ASSETS_DIR, exist_ok=True)

# ============================================================================
# Color Palette
# ============================================================================
DARK_BLUE = (10, 10, 30, 255)    # PSP main menu background
ACCENT_RED = (200, 50, 50, 255)  # Highlight color
ACCENT_GOLD = (255, 215, 50, 255) # Gold accent
WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)


# ============================================================================
# Helper Functions
# ============================================================================

def rounded_rect(img, x, y, w, h, radius, color):
    """Draw a rectangle with rounded corners."""
    draw = ImageDraw.Draw(img)
    # Draw the rounded rectangle using arc corners
    # Top-left arc
    draw.chord([x, y, x + radius * 2, y + radius * 2], 180, 270, color)
    # Top-right arc
    draw.chord([x + w - radius * 2, y, x + w, y + radius * 2], 270, 360, color)
    # Bottom-left arc
    draw.chord([x, y + h - radius * 2, x + radius * 2, y + h], 90, 180, color)
    # Bottom-right arc
    draw.chord([x + w - radius * 2, y + h - radius * 2, x + w, y + h], 0, 90, color)
    # Fill the center rectangles
    draw.rectangle([x + radius, y, x + w - radius, y + h], fill=color)  # Middle
    draw.rectangle([x, y + radius, x + w, y + h - radius], fill=color)  # Middle vertical


# ============================================================================
# XMB Icon Generation (ICON0.PNG)
# ============================================================================

def generate_icon0():
    """Generate ICON0.PNG for PSP XMB menu (144x80 with rounded corners)."""
    width, height = PSP_ICON_SIZE
    img = Image.new("RGBA", (width, height), DARK_BLUE)

    # Draw rounded background
    rounded_rect(img, 0, 0, width, height, radius=12, color=DARK_BLUE)

    # Inner padding area
    padding = 16
    inner_width = width - padding * 2
    inner_height = height - padding * 2

    # Draw central game logo/emblem
    cx = width // 2
    cy = height // 2

    # Knight silhouette / game symbol
    # Draw a stylized sword/spiral shape
    # Outer circle boundary
    radius = min(inner_width, inner_height) // 3
    # Circle center
    ox = cx
    oy = cy

    # Draw spiral pattern representing soul knight theme
    for i in range(8):
        angle = i * math.pi / 4
        x1 = int(ox + (radius - 4) * math.cos(angle))
        y1 = int(oy + (radius - 4) * math.sin(angle))
        x2 = int(ox + radius * math.cos(angle))
        y2 = int(oy + radius * math.sin(angle))
        # Draw line segment
        for t in range(10):
            t_norm = t / 10
            x = int(x1 + (x2 - x1) * t_norm)
            y = int(y1 + (y2 - y1) * t_norm)
            if 0 < x < width and 0 < y < height:
                img.putpixel((x, y), ACCENT_GOLD)

    # Add game text "SOUL KNIGHT" in small pixels
    # We'll just add a placeholder
    font_text = "SK"
    try:
        # Try to use a small font
        fnt = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 20)
    except:
        fnt = ImageFont.load_default()

    # Write "SOUL" on left, "KNIGHT" on right (simplified)
    draw = ImageDraw.Draw(img)
    draw.text((20, 25), "SOUL", fill=ACCENT_GOLD, font=fnt)
    draw.text((75, 25), "KNIGHT", fill=ACCENT_GOLD, font=fnt)

    # Add border accent line
    for i in range(4):
        img.putpixel((i, i), ACCENT_RED)
        img.putpixel((width - 1 - i, i), ACCENT_RED)
        img.putpixel((i, height - 1 - i), ACCENT_RED)
        img.putpixel((width - 1 - i, height - 1 - i), ACCENT_RED)

    # Save
    icon0_path = os.path.join(OUTPUT_DIR, "ICON0.PNG")
    img.save(icon0_path, "PNG")
    print(f"  Saved: {icon0_path} ({width}x{height})")
    return img


# ============================================================================
# XMB Background Generation (PIC1.PNG)
# ============================================================================

def generate_pic1():
    """Generate PIC1.PNG for PSP XMB menu (480x272 background art)."""
    width, height = PSP_SCREEN_SIZE
    img = Image.new("RGBA", (width, height), DARK_BLUE)

    # Draw gradient background (dark to medium blue)
    for y in range(height):
        # Interpolate blue color
        ratio = y / (height - 1)
        r = int(10 + (30 - 10) * ratio)
        g = int(10 + (30 - 10) * ratio)
        b = int(30 + (50 - 30) * ratio)  # Slightly brighter bottom
        for x in range(width):
            img.putpixel((x, y), (r, g, b, 255))

    # Draw decorative gradient line at top
    for x in range(width):
        ratio = x / (width - 1)
        r = int(200 * (1 - ratio) + 50 * ratio)
        g = int(50 * (1 - ratio) + 100 * ratio)
        b = int(100 * (1 - ratio) + 200 * ratio)
        img.putpixel((x, 5), (r, g, b, 255))
        img.putpixel((x, 4), (r, g, b, 255))
        img.putpixel((x, 6), (r, g, b, 255))

    # Draw decorative line at bottom
    for x in range(width):
        ratio = x / (width - 1)
        r = int(50 * (1 - ratio) + 200 * ratio)
        g = int(100 * (1 - ratio) + 50 * ratio)
        b = int(200 * (1 - ratio) + 100 * ratio)
        img.putpixel((x, height - 1), (r, g, b, 255))
        img.putpixel((x, height - 2), (r, g, b, 255))
        img.putpixel((x, height - 3), (r, g, b, 255))

    # Draw central logo/emblem larger than ICON0
    cx = width // 2
    cy = height // 2 - 20

    # Large decorative circle
    radius = 60
    for dy in range(-radius, radius + 1):
        for dx in range(-radius, radius + 1):
            if dx * dx + dy * dy <= radius * radius:
                x = cx + dx
                y = cy + dy
                if 0 <= x < width and 0 <= y < height:
                    # Brighter near center
                    dist = math.sqrt(dx * dx + dy * dy)
                    intensity = int(255 * (1 - dist / radius) * 0.5)
                    current = img.getpixel((x, y))
                    new_r = min(255, current[0] + intensity)
                    new_g = min(255, current[1] + intensity // 2)
                    new_b = min(255, current[2] + intensity // 3)
                    img.putpixel((x, y), (new_r, new_g, new_b, 255))

    # Draw game name "SOUL KNIGHT" in large text
    try:
        fnt = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 60)
    except:
        fnt = ImageFont.load_default()

    draw = ImageDraw.Draw(img)
    # Split text: "SOUL" top, "KNIGHT" bottom
    draw.text((30, 40), "SOUL", fill=ACCENT_GOLD, font=fnt)
    draw.text((30, 120), "KNIGHT", fill=ACCENT_GOLD, font=fnt)

    # Draw elemental icons around the text
    elemental_colors = [
        ("fire", ACCENT_RED),
        ("ice", (50, 150, 255, 255)),
        ("lightning", (255, 255, 0, 255)),
        ("physical", WHITE),
    ]

    element_chars = ["F", "I", "L", "P"]
    for i, (ename, ecolor) in enumerate(zip(elemental_colors, elemental_colors)):
        # Position around center
        angle = i * math.pi / 2
        dist = 80
        ex = int(cx + dist * math.cos(angle))
        ey = int(cy + dist * math.sin(angle))

        # Draw element letter
        draw.text((ex - 8, ey - 10), element_chars[i], fill=ecolor)

        # Draw small associated shape
        if ename == "fire":
            # Triangle
            draw.polygon([(ex, ey - 12), (ex - 8, ey + 8), (ex + 8, ey + 8)], fill=ecolor)
        elif ename == "ice":
            # Diamond
            draw.polygon([(ex, ey - 8), (ex - 8, ey), (ex, ey + 8), (ex + 8, ey)], fill=ecolor)
        elif ename == "lightning":
            # Z shape
            draw.line([(ex - 8, ey - 8), (ex, ey), (ex + 8, ey - 8)], fill=ecolor, width=3)
        elif ename == "physical":
            # Sword outline
            draw.line([(ex - 6, ey), (ex, ey - 10), (ex + 6, ey)], fill=ecolor, width=3)

    # Add subtle noise for retro texture
    np.random.seed(123)
    noise = np.random.randint(0, 5, (width, height, 3))
    arr = np.array(img)
    for y in range(height):
        for x in range(width):
            r, g, b, a = arr[y, x]
            r = min(255, r + noise[y, x, 0])
            g = min(255, g + noise[y, x, 1])
            b = min(255, b + noise[y, x, 2])
            arr[y, x] = [r, g, b, a]
    img = Image.fromarray(arr, "RGBA")

    # Save
    pic1_path = os.path.join(OUTPUT_DIR, "PIC1.PNG")
    img.save(pic1_path, "PNG")
    print(f"  Saved: {pic1_path} ({width}x{height})")
    return img


# ============================================================================
# SND0.AT3 Metadata (Stub)
# ============================================================================

def generate_snd0_at3():
    """Generate SND0.AT3 stub file for PSP XMB audio metadata.
    This is a text/header file format, not actual audio."""
    at3_path = os.path.join(OUTPUT_DIR, "SND0.AT3")

    # AT3 is Sony's Adps3 format, but we create a text metadata stub
    # for the XMB to read. In real PSP, this contains codec info.
    at3_content = """<?xml version="1.0" encoding="UTF-8"?>
<at3 version="1">
    <codec>ATRAC3</codec>
    <channelmode>STEREO</channelmode>
    <samplefrequency>44100</samplefrequency>
    <bitrate>132</bitrate>
    <padding>0</padding>
    <layout>INTERLEAVED</layout>
    <streaminfo>
        <samples>110250</samples>
        <duration>2.5</duration>
    </streaminfo>
    <title>Soul Knight PSP Menu Theme</title>
    <author>Procedural Generator</author>
</at3>"""

    with open(at3_path, "w", encoding="utf-8") as f:
        f.write(at3_content)

    print(f"  Saved: {at3_path} (AT3 metadata stub)")
    return at3_path


# ============================================================================
# Main
# ============================================================================

def main():
    print("=" * 60)
    print("Soul Knight PSP-3008 - XMB Art Generator")
    print("=" * 60)

    print("\n[1/4] Generating ICON0.PNG...")
    icon0 = generate_icon0()

    print("\n[2/4] Generating PIC1.PNG...")
    pic1 = generate_pic1()

    print("\n[3/4] Generating SND0.AT3 metadata...")
    snd0 = generate_snd0_at3()

    print("\n[4/4] All XMB art generated successfully!")
    print("\nOutput files:")
    print(f"  - {os.path.join(OUTPUT_DIR, 'ICON0.PNG')}")
    print(f"  - {os.path.join(OUTPUT_DIR, 'PIC1.PNG')}")
    print(f"  - {os.path.join(OUTPUT_DIR, 'SND0.AT3')}")

    return 0


if __name__ == "__main__":
    sys.exit(main())