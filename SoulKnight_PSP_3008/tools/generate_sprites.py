#!/usr/bin/env python3
"""soulknight_psp3008/tools/generate_sprites.py
Процедурный пиксель-арт генератор: рисует готовые атласы 512x512
для всех спрайтов игры Soul Knight PSP-3008.
"""

import os
import sys
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

# ============================================================================
# PSP-3008 Configuration
# ============================================================================
PSP_SCREEN_WIDTH = 480
PSP_SCREEN_HEIGHT = 272
MAX_TEXTURE_SIZE = 512
ASSETS_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "assets")
OUTPUT_DIR = os.path.join(os.path.dirname(__file__), "..", "src", "gfx", "data")

os.makedirs(OUTPUT_DIR, exist_ok=True)
os.makedirs(ASSETS_DIR, exist_ok=True)

# ============================================================================
# Color Palette (Retro 16-color with alpha)
# ============================================================================
COLORS = {
    "transparent": (0, 0, 0, 0),
    "white": (255, 255, 255, 255),
    "red": (255, 50, 50, 255),
    "green": (50, 255, 50, 255),
    "blue": (50, 100, 255, 255),
    "yellow": (255, 255, 50, 255),
    "cyan": (50, 255, 255, 255),
    "magenta": (255, 50, 255, 255),
    "orange": (255, 150, 50, 255),
    "purple": (200, 50, 255, 255),
    "brown": (150, 100, 50, 255),
    "gray": (100, 100, 100, 255),
    "light_gray": (200, 200, 200, 255),
    "dark_gray": (30, 30, 30, 255),
    "pink": (255, 175, 200, 255),
}

# ============================================================================
# Helper Functions
# ============================================================================

def get_color(name):
    """Get RGBA color tuple by name."""
    return COLORS.get(name, COLORS["white"])


def draw_rect(surface, x, y, w, h, color, border=None):
    """Draw a rectangle on a surface."""
    arr = np.array(surface)
    for i in range(x, min(x + w, surface.width)):
        for j in range(y, min(y + h, surface.height)):
            if 0 <= i < surface.width and 0 <= j < surface.height:
                r, g, b, a = arr[j, i]
                nr, nb, ng, na = color
                # Simple blend if partially transparent
                if a > 0:
                    arr[j, i] = [nr, nb, ng, 255]
    if border:
        # Draw border
        pass  # Simplified


def draw_line(surface, x1, y1, x2, y2, color, width=1):
    """Draw a line using Bresenham's algorithm."""
    arr = np.array(surface)
    dx = abs(x2 - x1)
    dy = abs(y2 - y1)
    sx = 1 if x1 < x2 else -1
    sy = 1 if y1 < y2 else -1
    err = dx - dy

    while True:
        if 0 <= x1 < surface.width and 0 <= y1 < surface.height:
            arr[y1, x1] = color
        if x1 == x2 and y1 == y2:
            break
        e2 = 2 * err
        if e2 > -dy:
            err -= dy
            x1 += sx
        if e2 < dx:
            err += dx
            y1 += sy


# ============================================================================
# Sprite Generator Class
# ============================================================================

class SpriteGenerator:
    def __init__(self, atlas_size=MAX_TEXTURE_SIZE):
        self.atlas_size = atlas_size
        self.atlas = Image.new("RGBA", (atlas_size, atlas_size), (0, 0, 0, 0))
        self.draw = ImageDraw.Draw(self.atlas)
        self.positions = {}

    def add_sprite(self, name, x, y, width, height, color_pattern=None):
        """Add a sprite to the atlas at position (x, y)."""
        self.positions[name] = {
            "x": x,
            "y": y,
            "width": width,
            "height": height,
        }

        # Draw the sprite based on pattern
        if color_pattern:
            self._draw_by_pattern(name, x, y, width, height, color_pattern)
        else:
            # Default: draw a simple colored rectangle
            self._draw_simple_sprite(name, x, y, width, height)

    def _draw_simple_sprite(self, name, x, y, width, height):
        """Draw a simple colored sprite."""
        # Choose color based on name
        color_name = name.split("_")[0] if "_" in name else "white"
        color = get_color(color_name)
        r, g, b, a = color

        # Draw the sprite area
        for i in range(width):
            for j in range(height):
                px = x + i
                py = y + j
                if 0 <= px < self.atlas_size and 0 <= py < self.atlas_size:
                    self.atlas.putpixel((px, py), color)

    def _draw_by_pattern(self, name, x, y, width, height, pattern):
        """Draw sprite based on pattern dictionary."""
        for py in range(height):
            for px in range(width):
                cell = pattern.get((px, py), "transparent")
                if cell != "transparent":
                    color = get_color(cell)
                    if color:
                        self.atlas.putpixel((x + px, y + py), color)

    def save_atlas(self, filename):
        """Save the RGBA atlas to file."""
        self.atlas.save(filename, "PNG")
        print(f"  Saved atlas: {filename}")

    def get_sprite_uvs(self, name):
        """Get UV coordinates for a sprite in the atlas."""
        if name not in self.positions:
            return None
        pos = self.positions[name]
        s0 = pos["x"] / self.atlas_size
        t0 = pos["y"] / self.atlas_size
        s1 = (pos["x"] + pos["width"]) / self.atlas_size
        t1 = (pos["y"] + pos["height"]) / self.atlas_size
        return s0, t0, s1, t1


# ============================================================================
# Weapon Icons (20 types)
# ============================================================================

def generate_weapon_atlas(gen):
    """Generate 20 weapon icons in a 5x4 grid."""
    weapons = [
        "pistol", "shotgun", "rifle", "laser", "rocket",
        "sword", "ray_gun", "frost_bite", "inferno", "thunder",
        "venom", "frostbolt", "sunblade", "void_walker", "flame_blaster",
        "glacial_shotgun", "fire_laser", "ice_laser", "lightning_pistol",
        "storm_rifle",
    ]

    # Arrange in 5 columns x 4 rows grid
    cols = 5
    rows = 4
    icon_w = 64
    icon_h = 64
    spacing = 8

    for i, weapon in enumerate(weapons):
        col = i % cols
        row = i // cols
        x = col * (icon_w + spacing) + spacing
        y = row * (icon_h + spacing) + spacing

        # Add background rectangle
        gen.add_sprite(f"weapon_{weapon}", x, y, icon_w, icon_h)

        # Draw weapon-specific pattern
        # Simple: draw a rectangle with different fill color per weapon
        color_map = {
            "pistol": "red",
            "shotgun": "orange",
            "rifle": "yellow",
            "laser": "cyan",
            "rocket": "magenta",
            "sword": "brown",
            "ray_gun": "green",
            "frost_bite": "light_blue",
            "inferno": "orange",
            "thunder": "yellow",
            "venom": "green",
            "frostbolt": "cyan",
            "sunblade": "pink",
            "void_walker": "purple",
            "flame_blaster": "red",
            "glacial_shotgun": "blue",
            "fire_laser": "yellow",
            "ice_laser": "cyan",
            "lightning_pistol": "magenta",
            "storm_rifle": "light_blue",
        }

        color = color_map.get(weapon, "white")

        # Draw weapon symbol (simple shapes)
        cx = x + icon_w // 2
        cy = y + icon_h // 2

        if weapon == "pistol":
            # Simple pistol: rectangle with trigger
            gen.draw.rectangle(
                [x + 10, y + 10, x + icon_w - 10, y + icon_h - 10],
                fill=get_color(color),
            )
            # Trigger
            draw_line(gen.atlas, cx - 5, y + icon_h - 5, cx + 5, y + icon_h - 10, get_color(color), 2)

        elif weapon == "shotgun":
            # Spread pattern: three dots
            size = 8
            for dx in [-size, 0, size]:
                for dy in [-size, 0, size]:
                    if dx != 0 or dy != 0:
                        draw_line(
                            gen.atlas,
                            cx + dx - size // 2,
                            cy + dy - size // 2,
                            cx + dx + size // 2,
                            cy + dy + size // 2,
                            get_color(color),
                            2,
                        )

        elif weapon == "rifle":
            # Rifle: long thin rectangle
            draw_line(gen.atlas, cx - 20, cy, cx + 20, cy, get_color(color), 3)
            # Scope
            gen.draw.rectangle([cx - 5, cy - 10, cx + 5, cy + 10], fill=get_color(color))

        elif weapon == "laser":
            # Laser: vertical beam with energy
            draw_line(gen.atlas, cx, y + 10, cx, y + icon_h - 10, get_color(color), 3)
            # Energy cells
            for ey in [y + 20, y + icon_h - 30]:
                gen.draw.ellipse([cx - 6, ey - 6, cx + 6, ey + 6], fill=get_color(color))

        elif weapon == "rocket":
            # Rocket: triangle + flame
            # Triangle body
            gen.draw.polygon(
                [
                    (cx, y + 10),
                    (x + icon_w - 10, y + icon_h - 10),
                    (x + 10, y + icon_h - 10),
                ],
                fill=get_color(color),
            )
            # Flame
            draw_line(gen.atlas, cx - 8, y + icon_h - 8, cx - 4, y + icon_h - 15, get_color(color), 2)
            draw_line(gen.atlas, cx, y + icon_h - 15, cx + 4, y + icon_h - 8, get_color(color), 2)
            draw_line(gen.atlas, cx + 8, y + icon_h - 8, cx + 4, y + icon_h - 15, get_color(color), 2)

        elif weapon == "sword":
            # Sword: cross shape
            draw_line(gen.atlas, cx - 15, cy, cx + 15, cy, get_color(color), 3)
            draw_line(gen.atlas, cx, y + 10, cx, y + icon_h - 10, get_color(color), 3)
            # Handle
            gen.draw.rectangle([cx - 8, y + 10, cx + 8, y + 30], fill=get_color(color))

        elif weapon == "ray_gun":
            # Ray gun: hexagonal shape
            points = []
            for i in range(6):
                angle = i * math.pi / 3 - math.pi / 2
                px = cx + int(20 * math.cos(angle))
                py = cy + int(20 * math.sin(angle))
                points.extend([px, py])
            gen.draw.polygon(points, fill=get_color(color))

        elif weapon == "frost_bite":
            # Frost: ice crystal
            for i in range(4):
                angle = i * math.pi / 2
                x_off = int(15 * math.cos(angle))
                y_off = int(15 * math.sin(angle))
                gen.draw.ellipse(
                    [cx - 8 + x_off, cy - 8 + y_off, cx + 8 + x_off, cy + 8 + y_off],
                    fill=get_color(color),
                )

        elif weapon == "inferno":
            # Fire: flame shape
            for fy in range(3):
                y_offset = fy * 8
                width = 20 - fy * 4
                draw_line(
                    gen.atlas,
                    cx - width // 2,
                    y + 10 + fy * 6,
                    cx + width // 2,
                    y + 16 + fy * 6,
                    get_color(color),
                    3,
                )

        elif weapon == "thunder":
            # Lightning: zig-zag
            for i in range(3):
                x_start = cx - 15 + i * 15
                x_end = cx - 5 + i * 15
                draw_line(gen.atlas, x_start, y + 10 + i * 12, x_end, y + 22 + i * 12, get_color(color), 2)

        elif weapon == "venom":
            # Poison: skull or toxic shape
            # Simple: cross with circles
            gen.draw.rectangle([cx - 10, y + 10, cx + 10, y + icon_h - 10], fill=get_color(color))
            # Eye sockets
            gen.draw.ellipse([cx - 6, y + 15, cx - 2, y + 21], fill=get_color("black"))
            gen.draw.ellipse([cx + 2, y + 15, cx + 6, y + 21], fill=get_color("black"))

        elif weapon == "frostbolt":
            # Frost bolt: bolt with ice pattern
            draw_line(gen.atlas, cx, y + 10, cx, y + icon_h - 10, get_color(color), 3)
            # Ice droplets
            for i in range(3):
                dy = 20 + i * 18
                gen.draw.ellipse([cx - 4, y + dy - 4, cx + 4, y + dy + 4], fill=get_color(color))

        elif weapon == "sunblade":
            # Sun blade: sun with rays
            gen.draw.ellipse([cx - 15, cy - 15, cx + 15, cy + 15], fill=get_color(color))
            # Rays
            for i in range(8):
                angle = i * math.pi / 4
                x1 = cx + int(14 * math.cos(angle))
                y1 = cy + int(14 * math.sin(angle))
                x2 = cx + int(25 * math.cos(angle))
                y2 = cy + int(25 * math.sin(angle))
                draw_line(gen.atlas, x1, y1, x2, y2, get_color("yellow"), 2)

        elif weapon == "void_walker":
            # Void: dark with glowing edges
            gen.draw.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=get_color(color))
            # Glowing ring
            draw_line(gen.atlas, cx - 14, cy, cx + 14, cy, get_color("magenta"), 2)
            draw_line(gen.atlas, cx, cy - 14, cx, cy + 14, get_color("magenta"), 2)

        elif weapon == "flame_blaster":
            # Flame blaster: large flame
            for fy in range(5):
                y_offset = fy * 5
                width = 25 - fy * 4
                intensity = 255 - fy * 50
                color_with_intensity = (intensity, 50 + fy * 30, 0, 255)
                draw_line(
                    gen.atlas,
                    cx - width // 2,
                    y + 8 + fy * 5,
                    cx + width // 2,
                    y + 15 + fy * 5,
                    color_with_intensity,
                    4,
                )

        elif weapon == "glacial_shotgun":
            # Glacial: ice spread
            size = 10
            for dx in [-size, 0, size]:
                for dy in [-size, 0, size]:
                    if dx != 0 or dy != 0:
                        gen.draw.ellipse(
                            [cx + dx - size // 2, cy + dy - size // 2, cx + dx + size // 2, cy + dy + size // 2],
                            fill=get_color(color),
                        )

        elif weapon == "fire_laser":
            # Fire laser: beam with fire effect
            draw_line(gen.atlas, cx, y + 10, cx, y + icon_h - 10, get_color(color), 3)
            # Fire particles
            for py in [y + 25, y + icon_h - 35]:
                gen.draw.ellipse([cx - 8, py - 8, cx + 8, py + 8], fill=get_color("orange"))

        elif weapon == "ice_laser":
            # Ice laser: cyan beam
            draw_line(gen.atlas, cx, y + 10, cx, y + icon_h - 10, get_color(color), 3)
            # Ice crystals
            for iy in range(3):
                y_pos = y + 20 + iy * 25
                gen.draw.ellipse([cx - 6, y_pos - 6, cx + 6, y_pos + 6], fill=get_color("light_blue"))

        elif weapon == "lightning_pistol":
            # Lightning pistol: small zap
            draw_line(gen.atlas, cx - 8, y + 20, cx + 8, y + 20, get_color(color), 3)
            draw_line(gen.atlas, cx - 5, y + 15, cx + 5, y + 25, get_color(color), 3)

        elif weapon == "storm_rifle":
            # Storm rifle: rifle with electric effect
            draw_line(gen.atlas, cx - 20, cy, cx + 20, cy, get_color(color), 3)
            # Electric arcs
            for i in range(3):
                x_off = i * 10
                draw_line(gen.atlas, cx - 18 + x_off, cy - 8, cx - 12 + x_off, cy + 8, get_color(color), 2)
                draw_line(gen.atlas, cx + 18 - x_off, cy - 8, cx + 12 - x_off, cy + 8, get_color(color), 2)


# ============================================================================
# Enemy Sprites (Basic types)
# ============================================================================

def generate_enemy_atlas(gen):
    """Generate enemy sprites in a grid."""
    enemies = [
        "goblin", "flyer", "rusher", "turret",
        "boss_mini1", "boss_mini2", "boss_mini3", "boss_mini4",
    ]

    cols = 4
    rows = 3
    icon_w = 64
    icon_h = 64
    spacing = 8

    for i, enemy in enumerate(enemies):
        if i >= cols * rows:
            break
        col = i % cols
        row = i // cols
        x = col * (icon_w + spacing) + spacing
        y = row * (icon_h + spacing) + spacing

        gen.add_sprite(f"enemy_{enemy}", x, y, icon_w, icon_h)

        # Draw enemy-specific pattern
        cx = x + icon_w // 2
        cy = y + icon_h // 2

        if enemy == "goblin":
            # Green goblin: round body, big head
            gen.draw.ellipse([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=get_color("green"))
            # Eyes
            gen.draw.ellipse([cx - 6, cy - 6, cx - 2, cy - 2], fill=get_color("white"))
            gen.draw.ellipse([cx + 2, cy - 6, cx + 6, cy - 2], fill=get_color("white"))
            # Mouth
            draw_line(gen.atlas, cx - 4, cy + 4, cx + 4, cy + 4, get_color("white"), 2)

        elif enemy == "flyer":
            # Flyer: wing shape, purple
            gen.draw.ellipse([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=get_color("purple"))
            # Wings
            draw_line(gen.atlas, x + 15, cy, x + icon_w - 15, cy, get_color("purple"), 3)
            draw_line(gen.atlas, x + 10, cy - 10, x + 20, cy - 20, get_color("purple"), 2)
            draw_line(gen.atlas, x + 10, cy + 10, x + 20, cy + 20, get_color("purple"), 2)

        elif enemy == "rusher":
            # Rusher: red, lightning shape
            gen.draw.ellipse([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=get_color("red"))
            # Lightning pattern
            draw_line(gen.atlas, cx - 15, y + 10, cx - 5, y + icon_h - 10, get_color("red"), 3)
            draw_line(gen.atlas, cx + 5, y + 10, cx + 15, y + icon_h - 10, get_color("red"), 3)

        elif enemy == "turret":
            # Turret: gray, square with barrel
            gen.draw.rectangle([x + 10, y + 10, x + icon_w - 10, y + icon_h - 10], fill=get_color("gray"))
            # Barrel
            gen.draw.rectangle([cx - 3, y + 10, cx + 3, y + icon_h - 10], fill=get_color("dark_gray"))
            # Rotating mechanism
            draw_line(gen.atlas, cx, y + 10, cx, y + 20, get_color("gray"), 2)

        elif enemy.startswith("boss"):
            # Boss mini: crown/skull pattern
            size = 20
            # Crown
            for i in range(5):
                y_pos = y + 10 + i * 8
                gen.draw.line(
                    gen.atlas,
                    cx - size + i * 6,
                    y_pos,
                    cx - 4 + i * 6,
                    y_pos,
                    get_color("yellow"),
                    3,
                )
                gen.draw.line(
                    gen.atlas,
                    cx + 4 - i * 6,
                    y_pos,
                    cx + size - i * 6,
                    y_pos,
                    get_color("yellow"),
                    3,
                )

    # Save the atlas
    atlas_path = os.path.join(OUTPUT_DIR, "sprites_atlas512x512.png")
    gen.save_atlas(atlas_path)

    # Return UV mapping
    uvs = {}
    for name in positions.keys() if hasattr(gen, "positions") else []:
        uvs[name] = gen.get_sprite_uvs(name)
    return uvs


# ============================================================================
# Player/Character Sprites
# ============================================================================

def generate_player_atlas(gen):
    """Generate player character sprites (4 classes with animations)."""
    # 4 classes: Knight, Rogue, Alchemist, Engineer
    # Each with: idle, walk, roll animations
    classes_data = {
        "knight": {"color": "brown", "secondary": "gray"},
        "rouge": {"color": "red", "secondary": "light_red"},
        "alchemist": {"color": "purple", "secondary": "pink"},
        "engineer": {"color": "cyan", "secondary": "light_blue"},
    }

    # Each class has 3 animations: idle (1 sprite), walk (4 sprites), roll (2 sprites)
    animations = ["idle", "walk1", "walk2", "walk3", "walk4", "roll1", "roll2"]

    for class_name, cls_data in classes_data.items():
        for anim in animations:
            # Unique position per class+anim
            # 4 classes * 7 animations = 28 sprites, arranged 4x7 grid
            idx = list(classes_data.keys()).index(class_name)
            anim_idx = animations.index(anim)
            col = idx * 7 + anim_idx % 7  # Spread across grid
            row = (idx * 7 + anim_idx) // 7

            # But let's do simpler: just 4 sprites per class in a row
            x = col * 72 + 20
            y = 20 + list(classes_data.keys()).index(class_name) * 80

            gen.add_sprite(f"{class_name}_{anim}", x, y, 64, 64)

            # Draw simple representation
            cx = x + 32
            cy = y + 32
            color = get_color(cls_data["color"])

            if anim == "idle":
                # Stick figure
                gen.draw.line(gen.atlas, cx, y + 10, cx, y + 50, color, 3)  # Body
                gen.draw.line(gen.atlas, cx - 15, y + 30, cx - 30, y + 50, color, 3)  # Left arm
                gen.draw.line(gen.atlas, cx + 15, y + 30, cx + 30, y + 50, color, 3)  # Right arm
                gen.draw.line(gen.atlas, cx - 8, y + 50, cx - 15, y + 60, color, 2)  # Left leg
                gen.draw.line(gen.atlas, cx + 8, y + 50, cx + 15, y + 60, color, 2)  # Right leg

            elif anim.startswith("walk"):
                # Walking pose - alternate leg/arm
                phase = int(anim[-1])  # 1-4
                # Simple: just show movement direction
                if phase % 2 == 1:
                    # Left side
                    gen.draw.line(gen.atlas, cx - 15, y + 30, cx - 30, y + 60, color, 3)
                    gen.draw.line(gen.atlas, cx + 15, y + 30, cx + 30, y + 50, color, 3)
                else:
                    # Right side
                    gen.draw.line(gen.atlas, cx - 15, y + 30, cx - 30, y + 50, color, 3)
                    gen.draw.line(gen.atlas, cx + 15, y + 30, cx + 30, y + 60, color, 3)

            elif anim.startswith("roll"):
                # Roll: simplified circle + motion lines
                gen.draw.ellipse([cx - 20, cy - 15, cx + 20, cy + 15], fill=color)
                # Motion lines
                draw_line(gen.atlas, x, y + 32, x + 64, y + 32, get_color("white"), 1,)
                draw_line(gen.atlas, x, y + 48, x + 64, y + 48, get_color("white"), 1,)


# ============================================================================
# Tilemap / Biome Sprites
# ============================================================================

def generate_tile_atlas(gen):
    """Generate tilemap sprites for 3 biomes."""
    tiles = [
        "dirt", "stone", "wood", "grass", "ice",
        "lava", "crystal", "mud", "poison_totem", "chest",
    ]

    cols = 5
    rows = 2
    icon_w = 48
    icon_h = 48
    spacing = 6

    for i, tile in enumerate(tiles):
        if i >= cols * rows:
            break
        col = i % cols
        row = i // cols
        x = col * (icon_w + spacing) + spacing
        y = row * (icon_h + spacing) + spacing

        gen.add_sprite(f"tile_{tile}", x, y, icon_w, icon_h)

        cx = x + icon_w // 2
        cy = y + icon_h // 2
        color = get_color("light_gray")

        if tile == "dirt":
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
        elif tile == "stone":
            # Stone: rough gray rectangle
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Texture dots
            for _ in range(5):
                px = x + 20 + np.random.randint(0, 40)
                py = y + 20 + np.random.randint(0, 40)
                gen.draw.ellipse([px - 2, py - 2, px + 2, py + 2], fill=get_color("dark_gray"))
        elif tile == "wood":
            # Wood planks
            for py in range(3):
                gen.draw.line(
                    gen.atlas,
                    x + 8,
                    y + 16 + py * 16,
                    x + icon_w - 8,
                    y + 16 + py * 16,
                    get_color("brown"),
                    2,
                )
        elif tile == "grass":
            # Grass: green with some variation
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Random grass blades
            for _ in range(8):
                gx = x + 15 + np.random.randint(0, 30)
                gy = y + 15 + np.random.randint(0, 30)
                gen.draw.ellipse([gx - 1, gy - 6, gx + 1, gy], fill=get_color("green"))
        elif tile == "ice":
            # Ice: light blue, cracked
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Cracks
            draw_line(gen.atlas, x + 10, y + 10, x + icon_w - 10, y + icon_h - 10, get_color("light_blue"), 2)
            draw_line(gen.atlas, x + 10, y + icon_h - 10, x + icon_w - 10, y + 10, get_color("light_blue"), 2)
        elif tile == "lava":
            # Lava: orange with flow pattern
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Flow arcs
            for i in range(3):
                y_off = 12 + i * 12
                draw_line(
                    gen.atlas,
                    x + 15,
                    y + y_off,
                    x + icon_w - 15,
                    y + y_off + 6,
                    get_color("orange"),
                    2,
                )
        elif tile == "crystal":
            # Crystal: purple geometric
            # Diamond
            gen.draw.line(gen.atlas, cx, y + 10, x + icon_w - 10, cy, get_color("purple"), 4)
            gen.draw.line(gen.atlas, cx, y + icon_h - 10, x + 10, cy, get_color("purple"), 4)
            # Center
            gen.draw.ellipse([cx - 6, cy - 6, cx + 6, cy + 6], fill=get_color("white"))
        elif tile == "mud":
            # Mud: dark brown
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Footprint simulation
            gen.draw.ellipse([cx - 12, cy - 8, cx + 12, cy + 8], fill=get_color("dark_gray"))
        elif tile == "poison_totem":
            # Poison totem: wooden stake + purple glow
            gen.draw.rectangle([x + 12, y + 12, x + icon_w - 12, y + icon_h - 12], fill=color)
            # Top circle
            gen.draw.ellipse([cx - 10, y + 12, cx + 10, y + 22], fill=get_color("purple"))
            # Swirl
            for i in range(4):
                angle = i * math.pi / 2
                x_off = int(6 * math.cos(angle))
                y_off = int(6 * math.sin(angle))
                gen.draw.ellipse(
                    [cx - 6 + x_off, y + 18 + y_off, cx + 6 + x_off, y + 24 + y_off],
                    fill=get_color("magenta"),
                )
        elif tile == "chest":
            # Chest: brown with lock
            gen.draw.rectangle([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Lock hasp
            draw_line(gen.atlas, cx - 6, y + 12, cx - 6, y + icon_h - 12, get_color("gray"), 2)
            draw_line(gen.atlas, cx - 4, y + 12, cx - 4, y + icon_h - 12, get_color("gray"), 2)
            # Keyhole
            gen.draw.circle([cx - 1, cy], 3, fill=get_color("gray"))


# ============================================================================
# UI Icons
# ============================================================================

def generate_ui_atlas(gen):
    """Generate UI icons for HUD."""
    ui_elements = [
        "hp_bar", "energy_bar", "coin", "compass",
        "menu", "pause", "confirm", "cancel",
    ]

    cols = 4
    rows = 2
    icon_w = 48
    icon_h = 48
    spacing = 8

    for i, elem in enumerate(ui_elements):
        if i >= cols * rows:
            break
        col = i % cols
        row = i // cols
        x = col * (icon_w + spacing) + spacing
        y = row * (icon_h + spacing) + spacing

        gen.add_sprite(f"ui_{elem}", x, y, icon_w, icon_h)

        cx = x + icon_w // 2
        cy = y + icon_h // 2
        color = get_color("white")

        if elem == "hp_bar":
            # HP bar: red rectangle with fill
            gen.draw.rectangle([x + 8, y + 22, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Fill portion (3/4)
            fill_w = (icon_w - 16) * 3 // 4
            gen.draw.rectangle([x + 8, y + 22, x + 8 + fill_w, y + icon_h - 8], fill=get_color("red"))

        elif elem == "energy_bar":
            # Energy bar: cyan rectangle
            gen.draw.rectangle([x + 8, y + 22, x + icon_w - 8, y + icon_h - 8], fill=color)
            # Fill portion (1/2)
            fill_w = (icon_w - 16) // 2
            gen.draw.rectangle([x + 8, y + 22, x + 8 + fill_w, y + icon_h - 8], get_color("cyan"))

        elif elem == "coin":
            # Coin: golden circle with cross
            gen.draw.ellipse([x + 8, y + 8, x + icon_w - 8, y + icon_h - 8], fill=get_color("yellow"))
            # Cross
            draw_line(gen.atlas, cx - 12, cy, cx + 12, cy, get_color("brown"), 3)
            draw_line(gen.atlas, cx, cy - 12, cx, cy + 12, get_color("brown"), 3)

        elif elem == "compass":
            # Compass: N, S, E, W
            directions = [("N", 0, -20), ("S", 0, 20), ("E", 20, 0), ("W", -20, 0)]
            for dir_name, dx, dy in directions:
                xp = cx + dx
                yp = cy + dy
                # Arrow head
                draw_line(gen.atlas, xp, yp, cx + dx - 5 * (dx if dx else 0), cy + dy - 5 * (dy if dy else 0), get_color("white"), 2)
                # Label would go here in real implementation

        elif elem == "menu":
            # Menu: list icon
            gen.draw.rectangle([x + 10, y + 10, x + icon_w - 10, y + icon_h - 10], fill=color)
            # Three lines
            draw_line(gen.atlas, cx, y + 18, cx, y + 30, get_color("white"), 3)
            draw_line(gen.atlas, cx, y + 34, cx, y + 46, get_color("white"), 3)
            draw_line(gen.atlas, cx, y + 50, cx, y + 62, get_color("white"), 3)

        elif elem == "pause":
            # Pause: two bars
            draw_line(gen.atlas, cx - 8, y + 18, cx - 8, y + 34, get_color("white"), 3)
            draw_line(gen.atlas, cx + 8, y + 18, cx + 8, y + 34, get_color("white"), 3)

        elif elem == "confirm":
            # Confirm: check mark
            draw_line(gen.atlas, cx - 12, cy - 6, cx, cy + 6, get_color("white"), 3)
            draw_line(gen.atlas, cx, cy + 6, cx + 12, cy - 6, get_color("white"), 3)

        elif elem == "cancel":
            # Cancel: X mark
            draw_line(gen.atlas, cx - 12, cy - 6, cx + 12, cy + 6, get_color("white"), 3)
            draw_line(gen.atlas, cx - 12, cy + 6, cx + 12, cy - 6, get_color("white"), 3)


# ============================================================================
# Main Generation Function
# ============================================================================

def main():
    print("=" * 60)
    print("Soul Knight PSP-3008 - Sprite Atlas Generator")
    print("=" * 60)

    # Create main atlas
    gen = SpriteGenerator(MAX_TEXTURE_SIZE)

    print("\n[1/5] Generating weapon icons...")
    generate_weapon_atlas(gen)

    print("\n[2/5] Generating enemy sprites...")
    generate_enemy_atlas(gen)

    print("\n[3/5] Generating player character sprites...")
    generate_player_atlas(gen)

    print("\n[4/5] Generating tilemap/biome tiles...")
    generate_tile_atlas(gen)

    print("\n[5/5] Generating UI icons...")
    generate_ui_atlas(gen)

    # Save final atlas
    atlas_path = os.path.join(OUTPUT_DIR, "sprites_atlas512x512.png")
    gen.save_atlas(atlas_path)

    # Save positions/metrics JSON for the engine
    metrics = {}
    for name, pos in gen.positions.items():
        metrics[name] = {
            "x": pos["x"],
            "y": pos["y"],
            "width": pos["width"],
            "height": pos["height"],
        }

    metrics_path = os.path.join(OUTPUT_DIR, "sprite_metrics.json")
    import json
    with open(metrics_path, "w") as f:
        json.dump(metrics, f, indent=2)

    print(f"\nAtlas saved: {atlas_path} ({MAX_TEXTURE_SIZE}x{MAX_TEXTURE_SIZE})")
    print(f"Metrics saved: {metrics_path}")
    print(f"Total sprites: {len(gen.positions)}")

    return 0


if __name__ == "__main__":
    sys.exit(main())