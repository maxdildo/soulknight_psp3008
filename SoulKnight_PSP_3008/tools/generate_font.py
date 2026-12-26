#!/usr/bin/env python3
"""soulknight_psp3008/tools/generate_font.py
Генератор растрового пиксельного шрифта (Bitmap Font) 8x8 и 16x16
с поддержкой кириллицы и латиницы. Вывод: atlas + font_metrics.hpp.
"""

import os
import sys
import math
import numpy as np
from PIL import Image, ImageDraw

# ============================================================================
# Configuration
# ============================================================================
PSP_SCREEN_WIDTH = 480
PSP_SCREEN_HEIGHT = 272
ASSETS_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "assets")
OUTPUT_DIR = os.path.join(os.path.dirname(__file__), "..", "src", "gfx", "data")

FONT_SIZES = {
    "SMALL": 8,
    "MEDIUM": 16,
}

# ============================================================================
# Character Sets
# ============================================================================
# Extended ASCII: Latin + Cyrillic
LATIN_CAPITAL = [
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
    "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
]

LATIN_SMALL = [
    "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m",
    "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z",
]

CYRILLIC_CAPITAL = [
    "А", "Б", "В", "Г", "Д", "Е", "Ж", "З", "И", "Й", "К", "Л", "М",
    "Н", "О", "П", "Р", "С", "Т", "У", "Ф", "Х", "Ц", "Ч", "Ш", "Щ",
    "Ъ", "Ы", "Ь", "Э", "Ю", "Я",
]

CYRILLIC_SMALL = [
    "а", "б", "в", "г", "д", "е", "ж", "з", "и", "й", "к", "л", "м",
    "н", "о", "п", "р", "с", "т", "у", "ф", "х", "ц", "ч", "ш", "щ",
    "ъ", "ы", "ь", "э", "ю", "я",
]

# Numbers
NUMBERS = ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9"]

# Special characters
SPECIALS = ["!", "@", "#", "$", "%", "^", "&", "*", "(", ")", "-", "_", "=", "+",
              "[", "]", "{", "}", "|", ":", ";", "\"", "'", "<", ">", ",", ".", "?", "/"]

# Combined character set
ALL_CHARACTERS = LATIN_SMALL + LATIN_CAPITAL + CYRILLIC_SMALL + CYRILLIC_CAPITAL + NUMBERS + SPECIALS

CHAR_COUNT = len(ALL_CHARACTERS)
print(f"Total characters in font: {CHAR_COUNT}")

# ============================================================================
# Font Generator Class
# ============================================================================

class FontGenerator:
    def __init__(self, font_size=8, atlas_size=256):
        self.font_size = font_size
        self.atlas_size = atlas_size
        self.atlas = Image.new("RGBA", (atlas_size, atlas_size), (0, 0, 0, 0))
        self.draw = ImageDraw.Draw(self.atlas)
        self.char_positions = {}
        self.char_metrics = {}

    def _char_to_position(self, char):
        """Convert character to grid position in atlas."""
        # Determine index
        if char in ALL_CHARACTERS:
            idx = ALL_CHARACTERS.index(char)
        else:
            # Use '?' as fallback
            idx = ALL_CHARACTERS.index("?") if "?" in ALL_CHARACTERS else 0

        # Grid: 16 characters per row for 8x8 font
        # For 16x16, we use 8 per row
        if self.font_size == 8:
            cols = 16
            cell_size = 8
        else:  # 16
            cols = 8
            cell_size = 16

        row = idx // cols
        col = idx % cols

        x = col * cell_size
        y = row * cell_size

        return x, y, cell_size

    def _draw_pixel(self, x, y, color=(255, 255, 255, 255)):
        """Draw a single pixel."""
        if 0 <= x < self.atlas_size and 0 <= y < self.atlas_size:
            self.atlas.putpixel((x, y), color)

    def _draw_rect(self, x, y, w, h, color=(255, 255, 255, 255)):
        """Draw filled rectangle."""
        for i in range(x, x + w):
            for j in range(y, y + h):
                self._draw_pixel(i, j, color)

    def _draw_sprite_font_char(self, char, pattern=None):
        """Draw a character using predefined pattern or simple rules."""
        x, y, size = self._char_to_position(char)

        if pattern:
            # Use predefined pattern
            for py in range(size):
                for px in range(size):
                    cell = pattern.get((px, py), "transparent")
                    if cell == "filled":
                        self._draw_pixel(x + px, y + py, (255, 255, 255, 255))
        elif char in "aeiouáéíóúàèìòâêîôû":
            # Vowels: open circle
            self._draw_circle(x + size // 2, y + size // 2, size // 3, "filled")
        elif char in "qwrtpsdfghjklzxcvbnm":
            # Consonants: simple stick figure approach
            # Vertical line
            self._draw_pixel(x + size // 2, y, "filled")
            self._draw_pixel(x + size // 2, y + size - 1, "filled")
            # Horizontal crossbar
            self._draw_pixel(x, y + size // 2, "filled")
            self._draw_pixel(x + size - 1, y + size // 2, "filled")
        elif char in "0123456789":
            # Numbers: seven-segment-like
            self._draw_digit_pattern(x, y, size)
        elif char in "!@#$%^&*":
            # Special: exclamation or asterisk
            if char == "!":
                self._draw_pixel(x + size // 2, y, "filled")
                self._draw_line_relative(x, y, 0, size - 1)
            elif char == "*":
                self._draw_line_relative(x, y, 0, size)
                self._draw_line_relative(x, y, size - 1, 0)
        elif char in "qwertasdfgzxcv":
            # More consonants - basic shapes
            self._draw_rect(x + 2, y + 2, size - 4, size - 4, "filled")
        else:
            # Default: small filled rect
            self._draw_rect(x + 1, y + 1, size - 2, size - 2, "filled")

        self.char_positions[char] = (x, y, size)

    def _draw_line_relative(self, x, y, dx, dy, color=(255, 255, 255, 255)):
        """Draw line from (x,y) by (dx,dy)."""
        step = 1 if dx != 0 or dy != 0 else 0
        if abs(dx) > abs(dy):
            steps = abs(dx)
        else:
            steps = abs(dy)
        for i in range(steps + 1):
            tx = x + int(dx * (i / steps))
            ty = y + int(dy * (i / steps))
            self._draw_pixel(tx, ty, color)

    def _draw_circle(self, cx, cy, r, mode="filled"):
        """Draw circle using midpoint algorithm."""
        if mode == "filled":
            for dy in range(-r, r + 1):
                for dx in range(-r, r + 1):
                    if dx * dx + dy * dy <= r * r:
                        self._draw_pixel(cx + dx, cy + dy, (255, 255, 255, 255))

    def _draw_digit_pattern(self, x, y, size):
        """Draw digit patterns (simplified seven-segment)."""
        # This is a simplified representation
        # Digits 0-9 in a small grid
        digit_w = size
        # We'll just draw a placeholder pattern for each digit
        # In a real implementation, this would have full seven-segment data
        if x + digit_w <= self.atlas_size:
            # Just draw a rect as placeholder
            self._draw_rect(x + 1, y + 1, digit_w - 2, size - 2, (255, 255, 255, 255))

    def generate_font(self, chars=None, font_size=8):
        """Generate font atlas for specified characters."""
        if chars is None:
            chars = ALL_CHARACTERS

        self.font_size = font_size
        self.char_positions = {}
        self.char_metrics = {}

        # Calculate grid dimensions
        if font_size == 8:
            cols = 16
            rows_needed = (len(chars) + cols - 1) // cols
            cell_size = 8
            atlas_width = min(cols * cell_size, self.atlas_size)
            atlas_height = min(rows_needed * cell_size, self.atlas_size)
        else:  # 16
            cols = 8
            rows_needed = (len(chars) + cols - 1) // cols
            cell_size = 16
            atlas_width = min(cols * cell_size, self.atlas_size)
            atlas_height = min(rows_needed * cell_size, self.atlas_size)

        # Resize atlas if needed
        self.atlas = self.atlas.resize((atlas_width, atlas_height), Image.LANCZOS)
        self.draw = ImageDraw.Draw(self.atlas)

        # Generate each character
        for i, char in enumerate(chars):
            if i >= rows_needed * cols:
                break
            self._draw_sprite_font_char(char)

        # Save metrics
        for char, (x, y, size) in self.char_positions.items():
            self.char_metrics[char] = {
                "x": x,
                "y": y,
                "width": size,
                "height": size,
                "xadvance": size,  # Horizontal advance
                "xoffset": 0,      # Left bearing
                "yoffset": 0,      # Top bearing
            }

        return self.atlas, self.char_metrics

    def save_atlas(self, filename):
        """Save the font atlas PNG."""
        self.atlas.save(filename, "PNG")
        print(f"  Saved font atlas: {filename}")

    def save_metrics_hpp(self, filename):
        """Save font metrics as C++ header file."""
        lines = []
        lines.append("// ==========================================================================")
        lines.append("// Font Metrics Generated by generate_font.py")
        lines.append("// ==========================================================================")
        lines.append("")
        lines.append("#ifndef HK_PSP_FONT_METRICS_HPP")
        lines.append("#define HK_PSP_FONT_METRICS_HPP")
        lines.append("")
        lines.append("// Font configuration")
        lines.append(f"#define FONT_SIZE {self.font_size}")
        lines.append(f"#define FONT_CHAR_COUNT {len(self.char_positions)}")
        lines.append(f"#define FONT_ATLAS_WIDTH {self.atlas.width}")
        lines.append(f"#define FONT_ATLAS_HEIGHT {self.atlas.height}")
        lines.append("")
        lines.append("// Character metrics: { char_id, x, y, width, height, xadvance, xoffset, yoffset }")
        lines.append("static const struct {")
        lines.append("    const char char;")
        lines.append("    uint8_t x;")
        lines.append("    uint8_t y;")
        lines.append("    uint8_t width;")
        lines.append("    uint8_t height;")
        lines.append("    uint8_t xadvance;")
        lines.append("    int8_t xoffset;")
        lines.append("    int8_t yoffset;")
        lines.append("} g_font_metrics[] = {")

        # Sort chars for deterministic output
        sorted_chars = sorted(self.char_positions.keys())

        for char in sorted_chars:
            metrics = self.char_metrics[char]
            char_escaped = char.encode("unicode_escape").decode("ascii")
            lines.append(
                f"    {{ '{char_escaped}', {metrics['x']}, {metrics['y']}, "
                f"{metrics['width']}, {metrics['height']}, {metrics['xadvance']}, "
                f"{metrics['xoffset']}, {metrics['yoffset']} }},"
            )

        lines.append("};")
        lines.append("")
        lines.append("#endif /* HK_PSP_FONT_METRICS_HPP */")

        with open(filename, "w") as f:
            f.write("\n".join(lines))
        print(f"  Saved metrics: {filename}")


# ============================================================================
# Main Generation Functions
# ============================================================================

def generate_small_font():
    """Generate 8x8 pixel font with full character set."""
    print("Generating 8x8 pixel font...")
    gen = FontGenerator(font_size=8, atlas_size=128)  # 16 chars * 8 = 128px wide
    atlas, metrics = gen.generate_font(ALL_CHARACTERS, 8)

    # Save atlas
    atlas_path = os.path.join(OUTPUT_DIR, "font_atlas8x8.png")
    atlas.save(atlas_path, "PNG")

    # Save metrics header
    metrics_path = os.path.join(OUTPUT_DIR, "font_metrics8x8.hpp")
    gen.save_metrics_hpp(metrics_path)

    print(f"  Atlas: {atlas_path} ({atlas.width}x{atlas.height})")
    print(f"  Characters: {len(gen.char_positions)}")
    return 0


def generate_medium_font():
    """Generate 16x16 pixel font with extended character set."""
    print("Generating 16x16 pixel font...")
    gen = FontGenerator(font_size=16, atlas_size=256)  # 8 chars * 16 = 128px wide
    atlas, metrics = gen.generate_font(ALL_CHARACTERS[:64], 16)  # Reduced set for 16x16

    # Save atlas
    atlas_path = os.path.join(OUTPUT_DIR, "font_atlas16x16.png")
    atlas.save(atlas_path, "PNG")

    # Save metrics header
    metrics_path = os.path.join(OUTPUT_DIR, "font_metrics16x16.hpp")
    gen.save_metrics_hpp(metrics_path)

    print(f"  Atlas: {atlas_path} ({atlas.width}x{atlas.height})")
    print(f"  Characters: {len(gen.char_positions)}")
    return 0


# ============================================================================
# Main
# ============================================================================

def main():
    print("=" * 60)
    print("Soul Knight PSP-3008 - Font Generator")
    print("=" * 60)

    # Generate both font sizes
    generate_small_font()
    print()
    generate_medium_font()

    print("\nDone! Font files generated in src/gfx/data/")
    return 0


if __name__ == "__main__":
    sys.exit(main())