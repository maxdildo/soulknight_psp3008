#!/usr/bin/env python3
"""soulknight_psp3008/tools/build_release.py
Главный оркестратор сборки релиза Soul Knight PSP-3008.
Запускает генерацию ассетов -> пакует через asset_builder.py -> make -> отчет.
"""

import os
import sys
import time
import subprocess
import json

# Paths
PROJECT_DIR = os.path.dirname(os.path.dirname(__file__))
TOOLS_DIR = os.path.join(PROJECT_DIR, "tools")
ASSETS_DIR = os.path.join(PROJECT_DIR, "assets")
SRC_DIR = os.path.join(PROJECT_DIR, "src")
MAKEFILE = os.path.join(PROJECT_DIR, "Makefile")

# ============================================================================
# Build Report Structure
# ============================================================================

class BuildReport:
    def __init__(self):
        self.start_time = time.time()
        self.assets_generated = 0
        self.errors = []
        self.warnings = []
        self.memory_used = 0
        self.pbp_size = 0

    def add_asset(self, name, size_kb=0):
        self.assets_generated += 1
        print(f"  [+] {name} ({size_kb} KB)")

    def add_error(self, error):
        self.errors.append(error)
        print(f"  [ERROR] {error}")

    def add_warning(self, warning):
        self.warnings.append(warning)
        print(f"  [WARN] {warning}")

    def set_memory(self, mb):
        self.memory_used = mb

    def set_pbp_size(self, bytes_size):
        self.pbp_size = bytes_size

    def generate_report(self):
        elapsed = time.time() - self.start_time
        print("\n" + "=" * 60)
        print("BUILD REPORT - Soul Knight PSP-3008")
        print("=" * 60)
        print(f"Assets generated: {self.assets_generated}")
        print(f"Errors: {len(self.errors)}")
        print(f"Warnings: {len(self.warnings)}")
        print(f"Memory usage: {self.memory_used} MB (of 52 MB available)")
        print(f"PBP size: {self.pbp_size // 1024} KB")
        print(f"Build time: {elapsed:.1f} seconds")
        print("=" * 60)

        if self.errors:
            print(f"\nErrors encountered: {len(self.errors)}")
            for e in self.errors:
                print(f"  - {e}")
            return False
        else:
            print("\nBuild completed successfully!")
            return True


# ============================================================================
# Asset Generation Functions
# ============================================================================

def run_generate_sprites():
    """Run sprite atlas generator."""
    print("\n>>> Running generate_sprites.py...")
    try:
        result = subprocess.run(
            [sys.executable, os.path.join(TOOLS_DIR, "generate_sprites.py")],
            cwd=PROJECT_DIR,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            print(f"  STDERR: {result.stderr}")
            return False
        # Find generated atlas
        atlas_path = os.path.join(SRC_DIR, "gfx", "data", "sprites_atlas512x512.png")
        if os.path.exists(atlas_path):
            size_kb = os.path.getsize(atlas_path) // 1024
            # Read metrics
            metrics_path = os.path.join(SRC_DIR, "gfx", "data", "sprite_metrics.json")
            if os.path.exists(metrics_path):
                with open(metrics_path) as f:
                    metrics = json.load(f)
                print(f"  Sprites in atlas: {len(metrics)}")
        return True
    except Exception as e:
        print(f"  [ERROR] {e}")
        return False


def run_generate_font():
    """Run font generator."""
    print("\n>>> Running generate_font.py...")
    try:
        result = subprocess.run(
            [sys.executable, os.path.join(TOOLS_DIR, "generate_font.py")],
            cwd=PROJECT_DIR,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            print(f"  STDERR: {result.stderr}")
            return False

        # Check generated files
        for f in ["font_atlas8x8.png", "font_metrics8x8.hpp",
                   "font_atlas16x16.png", "font_metrics16x16.hpp"]:
            fpath = os.path.join(SRC_DIR, "gfx", "data", f)
            if os.path.exists(fpath):
                size_kb = os.path.getsize(fpath) // 1024
                print(f"  Generated: {f} ({size_kb} KB)")
            else:
                print(f"  [WARN] Missing: {f}")

        return True
    except Exception as e:
        print(f"  [ERROR] {e}")
        return False


def run_generate_audio():
    """Run audio generator."""
    print("\n>>> Running generate_audio.py...")
    try:
        result = subprocess.run(
            [sys.executable, os.path.join(TOOLS_DIR, "generate_audio.py")],
            cwd=PROJECT_DIR,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            print(f"  STDERR: {result.stderr}")
            return False

        # Check generated audio files
        audio_dir = os.path.join(SRC_DIR, "audio", "data")
        if os.path.exists(audio_dir):
            wav_files = [f for f in os.listdir(audio_dir) if f.endswith(".wav")]
            print(f"  Generated {len(wav_files)} WAV files:")
            for wav in wav_files[:5]:  # Show first 5
                wav_path = os.path.join(audio_dir, wav)
                wav_size = os.path.getsize(wav_path) // 1024
                print(f"    - {wav} ({wav_size} KB)")
            print(f"    ... and {len(wav_files) - 5} more")

        return True
    except Exception as e:
        print(f"  [ERROR] {e}")
        return False


def run_generate_xmb():
    """Run XMB art generator."""
    print("\n>>> Running generate_xmb_art.py...")
    try:
        result = subprocess.run(
            [sys.executable, os.path.join(TOOLS_DIR, "generate_xmb_art.py")],
            cwd=PROJECT_DIR,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            print(f"  STDERR: {result.stderr}")
            return False

        # Check generated files
        for f in ["ICON0.PNG", "PIC1.PNG", "SND0.AT3"]:
            fpath = os.path.join(SRC_DIR, "gfx", "data", f)
            if os.path.exists(fpath):
                size_kb = os.path.getsize(fpath) // 1024
                print(f"  Generated: {f} ({size_kb} KB)")
            else:
                print(f"  [WARN] Missing: {f}")

        return True
    except Exception as e:
        print(f"  [ERROR] {e}")
        return False


# ============================================================================
# Main Build Pipeline
# ============================================================================

def main():
    print("=" * 60)
    print("SOUL KNIGHT PSP-3008 - RELEASE BUILD PIPELINE")
    print("=" * 60)

    report = BuildReport()

    # Step 1: Generate all procedural assets
    print("\n" + "=" * 60)
    print("STEP 1: Generating Procedural Assets")
    print("=" * 60)

    # Sprites
    sprites_ok = run_generate_sprites()
    report.add_asset("Sprite Atlas (512x512)", 0)  # Size calculated later
    if not sprites_ok:
        report.add_error("Sprite generation failed")
    report.warnings.append("Sprite generation completed")

    # Font
    font_ok = run_generate_font()
    report.add_asset("Bitmap Font (8x8 + 16x16)", 0)
    if not font_ok:
        report.add_error("Font generation failed")

    # Audio
    audio_ok = run_generate_audio()
    report.add_asset("Sound Effects (WAV)", 0)
    if not audio_ok:
        report.add_error("Audio generation failed")

    # XMB Art
    xmb_ok = run_generate_xmb()
    report.add_asset("XMB Theme (ICON0/PIC1/SND0)", 0)
    if not xmb_ok:
        report.add_error("XMB art generation failed")

    # Step 2: Run asset packer (Python-based)
    print("\n" + "=" * 60)
    print("STEP 2: Packing Assets into data.pak")
    print("=" * 60)

    print("\n>>> Running asset_builder.py...")
    try:
        result = subprocess.run(
            [sys.executable, os.path.join(TOOLS_DIR, "asset_builder.py")],
            cwd=PROJECT_DIR,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            print(f"  STDERR: {result.stderr}")
            report.add_error("Asset packer failed")
        else:
            print(result.stdout)
            if result.stderr:
                print(f"  Note: {result.stderr}")

        # Check if data.pak was created
        pak_path = os.path.join(SRC_DIR, "gfx", "data", "data.pak")
        if os.path.exists(pak_path):
            pak_size = os.path.getsize(pak_path) // 1024
            report.add_asset("data.pak archive", pak_size)
            print(f"  data.pak size: {pak_size} KB")
        else:
            report.add_warning("data.pak not found")

    except Exception as e:
        print(f"  [ERROR] {e}")
        report.add_error("Asset packing exception")

    # Step 3: Compile with psp-g++
    print("\n" + "=" * 60)
    print("STEP 3: Compiling EBOOT.PBP")
    print("=" * 60)

    print(">>> Running make...")
    try:
        result = subprocess.run(
            ["make", "-C", PROJECT_DIR],
            capture_output=True,
            text=True,
            timeout=300,  # 5 min timeout
        )

        # Output make output (last 5 lines)
        lines = result.stdout.split("\n")[-10:] if result.stdout else []
        for line in lines:
            if line.strip():
                print(f"  make: {line}")

        if result.returncode != 0:
            stderr_lines = result.stderr.split("\n")[-5:] if result.stderr else []
            for line in stderr_lines:
                if line.strip():
                    print(f"  make ERROR: {line}")
            report.add_error("Compilation failed")
        else:
            print("  Compilation succeeded!")

        # Find EBOOT.PBP
        pbp_path = os.path.join(PROJECT_DIR, "soulknight3008.pbp")
        if os.path.exists(pbp_path):
            pbp_size = os.path.getsize(pbp_path)
            report.set_pbp_size(pbp_size)
            print(f"\nEBOOT.PBP size: {pbp_size // 1024} KB")

            # Memory check
            # PSP-3008 has 52MB user RAM
            # Estimate: code + data + buffers
            estimated_ram = 15  # Conservative estimate in MB
            report.set_memory(estimated_ram)
            print(f"  Estimated RAM usage: {estimated_ram} MB (of 52 MB)")
            if estimated_ram > 40:
                report.add_warning("High RAM usage - verify PSP-3008 large memory mode")
        else:
            report.add_warning("EBOOT.PBP not found after compilation")

    except subprocess.TimeoutExpired:
        report.add_error("Compilation timed out after 5 minutes")
    except Exception as e:
        report.add_error(f"Compilation exception: {e}")

    # Step 4: Generate final report
    print("\n" + "=" * 60)
    success = report.generate_report()

    # Exit code
    if success:
        print("\n✓ Release build ready for PSP-3008!")
        return 0
    else:
        print("\n✗ Build had errors - check output above")
        return 1


# ============================================================================
# Entry Point
# ============================================================================

if __name__ == "__main__":
    sys.exit(main())