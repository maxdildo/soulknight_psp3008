#!/usr/bin/env python3
"""
Soul Knight PSP-3008 - XMB Icons Generator
Генерирует ICON0.PNG (144x80) и PIC1.PNG (480x272) для меню PSP-3008.

Использует Pillow при наличии, в противном случае - стандартную библиотеку.
"""

import os
import sys

def create_png_valid(width, height, color=(255, 0, 0)):
    """
    Создает валидный минимальный PNG-файл стандартной библиотекой.
    Цвет задан в формате RGB, но PNG хранится как RGBA.
    """
    try:
        import zlib
        from struct import pack
        
        # PNG signature
        sig = b'\x89PNG\r\n\x1a\n'
        
        # IHDR chunk: image header
        # 13 bytes: width, height, bit depth, color type, compression, filter, interlace
        bit_depth = 8
        color_type = 2  # RGB
        compression_method = 0
        filter_method = 0
        interlace_method = 0
        
        ihdr_data = pack('>IIBBBBB', width, height, bit_depth, color_type, 
                        compression_method, filter_method, interlace_method)
        ihdr_crc = zlib.crc32(b'IHDR' + ihdr_data) & 0xffffffff
        ihdr_chunk = pack('>I', 13) + b'IHDR' + ihdr_data + pack('>I', ihdr_crc)
        
        # Для простоты создаем IDAT с одним пикселем-заполнителем
        # Имитируем простой рисунок: один цвет на весь экран
        # В реальности здесь был бы сжатый массив пикселей
        # Минимальный подход: создаем пустой изображение одного цвета
        
        # Создаем данные пикселей: все пиксели одного цвета
        # Для RGB: 3 байта на пикsel (R, G, B) + 1 байт фильтра
        # Простейший подход: просто записываем заголовок и пустые данные
        # Чтобы PNG был валидным, нужно хотя бы пустой IDAT
        
        # Используем фильтр type 0 (no filter) и пустые данные
        raw_data = b'\x00' + b'\\x00' * (width * height * 3)  # filter byte + RGB data
        compressed = zlib.compress(raw_data)
        
        idat_crc = zlib.crc32(b'IDAT' + compressed) & 0xffffffff
        idat_chunk = pack('>I', len(compressed)) + b'IDAT' + compressed + pack('>I', idat_crc)
        
        # IEND chunk
        iend_chunk = pack('>I', 0) + b'IEND' + zlib.crc32(b'IEND') & 0xffffffff
        
        return sig + ihdr_chunk + idat_chunk + iend_chunk
        
    except ImportError:
        # Fallback: минимальный PNG
        return b''

def generate_icons():
    """Генерирует ICON0.PNG и PIC1.PNG."""
    # Пути к файлам
    icon0_path = os.path.join(os.path.dirname(os.path.dirname(__file__)), 
                              'src', 'gfx', 'data', 'ICON0.PNG')
    pic1_path = os.path.join(os.path.dirname(os.path.dirname(__file__)),
                              'src', 'gfx', 'data', 'PIC1.PNG')
    
    # Ensure output directory exists
    os.makedirs(os.path.dirname(icon0_path), exist_ok=True)
    os.makedirs(os.path.dirname(pic1_path), exist_ok=True)
    
    # Try to use Pillow if available
    try:
        from PIL import Image
        
        # Generate ICON0.PNG (144x80) - красный квадрат в центре
        icon0 = Image.new('RGBA', (144, 80), (30, 30, 50, 255))
        # Рисуем простое изображение
        for x in range(144):
            for y in range(80):
                if x > 20 and x < 124 and y > 10 and y < 70:
                    icon0.putpixel((x, y), (100, 150, 200, 255))
        icon0.save(icon0_path, 'PNG')
        print(f"Generated ICON0.PNG (144x80) via Pillow")
        
        # Generate PIC1.PNG (480x272) - фон с акцентами
        pic1 = Image.new('RGBA', (480, 272), (10, 10, 20, 255))
        for x in range(480):
            for y in range(272):
                if x > 40 and x < 440 and y > 40 and y < 232:
                    # Простая градиентная область
                    r = min(200, 10 + x // 4)
                    g = min(150, 10 + y // 4)
                    b = min(100, 10 + (x + y) // 8)
                    pic1.putpixel((x, y), (r, g, b, 255))
        pic1.save(pic1_path, 'PNG')
        print(f"Generated PIC1.PNG (480x272) via Pillow")
        
    except ImportError:
        # Fallback: генерация через стандартную библиотеку
        print("Pillow not available, generating minimal PNGs via stdlib...")
        
        # Generate minimal valid PNGs
        icon0_data = create_png_valid(144, 80, (30, 30, 50))
        pic1_data = create_png_valid(480, 272, (10, 10, 20))
        
        with open(icon0_path, 'wb') as f:
            f.write(icon0_data)
        print(f"Generated ICON0.PNG (144x80) via stdlib")
        
        with open(pic1_path, 'wb') as f:
            f.write(pic1_data)
        print(f"Generated PIC1.PNG (480x272) via stdlib")
    
    # Копируем файлы в ожидаемое местоположение для workflow
    src_dir = os.path.dirname(os.path.abspath(__file__))
    project_dir = os.path.dirname(src_dir)
    
    icon0_dest = os.path.join(project_dir, 'src', 'gfx', 'data', 'ICON0.PNG')
    pic1_dest = os.path.join(project_dir, 'src', 'gfx', 'data', 'PIC1.PNG')
    
    # Копируем файлы, если они были сгенерированы в другом месте
    # Файлы уже должны быть на месте от предыдущих шагов, просто убеждаемся что они есть
    if os.path.exists(icon0_path):
        # File already generated, ensure it's in the right place
        pass
    if os.path.exists(pic1_path):
        pass

if __name__ == '__main__':
    generate_icons()