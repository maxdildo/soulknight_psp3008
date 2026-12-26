@echo off
title Soul Knight PSP-3008 - Pipeline генерации ассетов

echo.
echo ==========================================
echo SOUL KNIGHT PSP-3008 - Build Pipeline
echo ==========================================
echo.

:: Шаг 1: Спрайты
echo.
echo [1/5] Генерация спрайт-ательсов 512x512...
python tools\generate_sprites.py
if errorlevel 1 (
    echo [ERROR] generate_sprites.py failed
    pause
    exit /b 1
)

:: Шаг 2: Шрифты
echo.
echo [2/5] Генерация bitmap шрифтов...
python tools\generate_font.py
if errorlevel 1 (
    echo [ERROR] generate_font.py failed
    pause
    exit /b 1
)

:: Шаг 3: Звук
echo.
echo [3/5] Генерация звуковых эффектов (WAV)...
python tools\generate_audio.py
if errorlevel 1 (
    echo [ERROR] generate_audio.py failed
    pause
    exit /b 1
)

:: Шаг 4: XMB art
echo.
echo [4/5] Генерация XMB темы (ICON0/PIC1/SND0)...
python tools\generate_xmb_art.py
if errorlevel 1 (
    echo [ERROR] generate_xmb_art.py failed
    pause
    exit /b 1
)

:: Шаг 5: Пакет ассетов
echo.
echo [5/5] Пакет ассетов в data.pak...
python tools\asset_builder.py
if errorlevel 1 (
    echo [ERROR] asset_builder.py failed
    pause
    exit /b 1
)

echo.
echo ==========================================
echo УСПЕХ! Все ассеты сгенерированы.
echo ==========================================
echo.
echo Сгенерированные файлы:
echo   - src/gfx/data/sprites_atlas512x512.png
echo   - src/gfx/data/sprite_metrics.json
echo   - src/gfx/data/font_atlas8x8.png
echo   - src/gfx/data/font_metrics8x8.hpp
echo   - src/gfx/data/font_atlas16x16.png
echo   - src/gfx/data/font_metrics16x16.hpp
echo   - src/audio/data/sfx_*.wav (12+ файлов)
echo   - src/gfx/data/ICON0.PNG
echo   - src/gfx/data/PIC1.PNG
echo   - src/gfx/data/SND0.AT3
echo   - src/gfx/data/data.pak
echo.
echo Pipeline завершен успешно!
pause