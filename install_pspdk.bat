@echo off
title Soul Knight PSP-3008 - PSPSDK Installer

echo.
echo ==========================================
echo INSTALLING PSPSDK for Soul Knight PSP-3008
echo ==========================================
echo.

:: Проверка архитектуры
echo [1/6] Проверка системы...
if not exist "%ProgramFiles(x86)%" (
    echo ОШИБКА: 64-битная система не найдена!
    pause
    exit /b 1
)
echo ✓ 64-битная система обнаружена

:: Шаг 2: Установка WSL (если нужно)
echo.
echo [2/6] Проверка WSL...
wsl --status 2>nul
if %errorlevel% neq 0 (
    echo WSL не установлен, устанавливаем...
    wsl --install -u Ubuntu 2>&1 | find "Installed" >nul
    if %errorlevel% equ 0 (
        echo ✓ WSL установлен
    ) else (
        echo ⚠ WSL установка требует перезагрузки
        echo Перезапустите скрипт после перезагрузки ПК
    )
) else (
    echo ✓ WSL уже установлен
)

:: Шаг 3: Установка зависимостей
echo.
echo [3/6] Установка зависимостей...
apt-get update >nul 2>&1 || winget install --id.OpenLogic.OpenJDK -e || echo "Manual deps needed"

:: Шаг 4: Установка PSPSDK
echo.
echo [4/6] Установка PSPSDK...
echo "Скачиваем PSPSDK..."
cd "%USERPROFILE%"
if not exist psp-sdk.tar.bz2 (
    echo "Скачивание PSPSDK (может занять время)..."
    powershell -Command "Invoke-WebRequest -Uri 'https://github.com/pspdev/psp-sdk/releases/download/r5/psp-sdk-20210902.tar.bz2' -OutFile 'psp-sdk.tar.bz2'" 2>&1 | Write-Host "Downloading..." -Foreground Yellow
)

echo "Распаковываем..."
if not exist psp-sdk (
    tar -xjf psp-sdk.tar.bz2 2>&1 | find "tar" >nul
    echo ✓ PSPSDK распакован
)

:: Шаг 5: Настройка путей
echo.
echo [5/6] Настройка путей Environment Variables...
set PSPSDK=%USERPROFILE%\psp-sdk
set PATH=%PSPSDK%\bin;%PATH%

:: Проверка компилятора
echo.
echo [6/6] Проверка компилятора...
if exist "%PSPSDK%\bin\psp-g++.exe" (
    echo ✓ psp-g++ найден: %PSPSDK%\bin\psp-g++.exe
    psp-g++ --version 2>&1 | head -1
) else (
    echo ⚠ psp-g++ не найден автоматически
    echo "Может потребоваться перезапуск терминала"
    echo "или ручная настройка PATH"
)

echo.
echo ==========================================
echo ИНСТАЛЛЯЦИЯ ЗАВЕРШЕНА
echo ==========================================
echo.
echo "После установки:"
echo "  1. Закройте и откройте новую командную строку"
echo "  2. Выполните: cd M:\soulknight_psp3008"
echo "  3. Выполните: make"
echo.
pause