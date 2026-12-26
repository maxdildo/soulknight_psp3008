#!/usr/bin/env python3
"""Generate ICON0.PNG and PIC1.PNG for Soul Knight PSP-3008"""
from PIL import Image
import os

# Create ICON0.PNG (144x80)
icon0 = Image.new('RGBA', (144, 80), (30, 30, 50, 255))
for x in range(144):
    for y in range(80):
        if x > 20 and x < 124 and y > 10 and y < 70:
            icon0.putpixel((x, y), (100, 150, 200, 255))
icon0_path = os.path.join('src', 'gfx', 'data', 'ICON0.PNG')
icon0.save(icon0_path, 'PNG')
print(f'ICON0.PNG generated at {icon0_path}')

# Create PIC1.PNG (480x272)
pic1 = Image.new('RGBA', (480, 272), (10, 10, 20, 255))
for x in range(480):
    for y in range(272):
        if x > 40 and x < 440 and y > 40 and y < 232:
            r = min(200, 10 + x // 4)
            g = min(150, 10 + y // 4)
            b = min(100, 10 + (x + y) // 8)
            pic1.putpixel((x, y), (r, g, b, 255))
pic1_path = os.path.join('src', 'gfx', 'data', 'PIC1.PNG')
pic1.save(pic1_path, 'PNG')
print(f'PIC1.PNG generated at {pic1_path}')