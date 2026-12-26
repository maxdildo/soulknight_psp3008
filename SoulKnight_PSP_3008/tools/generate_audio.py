#!/usr/bin/env python3
"""soulknight_psp3008/tools/generate_audio.py
Процедурный синтезатор ретро-звуков (SFX) в формате 44.1 кГц 16-бит WAV.
Генерирует все звуки игры через numpy и scipy (или pure tone synthesis).
"""

import os
import sys
import math
import struct
import numpy as np
from PIL import Image

# ============================================================================
# Audio Configuration
# ============================================================================
SAMPLE_RATE = 44100
BIT_DEPTH = 16
DURATION = 0.5  # Default sound duration in seconds

# Output directory
ASSETS_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "assets")
OUTPUT_DIR = os.path.join(os.path.dirname(__file__), "..", "src", "audio", "data")

os.makedirs(OUTPUT_DIR, exist_ok=True)
os.makedirs(ASSETS_DIR, exist_ok=True)

# ============================================================================
# Waveform Generation Helpers
# ============================================================================

def generate_sine_wave(frequency, duration, sample_rate=SAMPLE_ATE):
    """Generate a sine wave."""
    t = np.linspace(0, duration, int(sample_rate * duration), endpoint=False)
    wave = np.sin(2 * np.pi * frequency * t)
    return wave


def generate_square_wave(frequency, duration, sample_rate=SAMPLE_RATE):
    """Generate a square wave."""
    t = np.linspace(0, duration, int(sample_rate * duration), endpoint=False)
    wave = np.sign(np.sin(2 * np.pi * frequency * t))
    return wave


def generate_noise(duration, sample_rate=SAMPLE_RATE):
    """Generate white noise."""
    np.random.seed(42)  # Deterministic
    noise = np.random.uniform(-1, 1, int(sample_rate * duration))
    return noise


# ============================================================================
# Audio Effect Presets
# ============================================================================

# Weapon fire parameters
WEAPON_FIRE_PARAMS = {
    "pistol": {"freq": 220, "wave": "sine", "decay": 0.1, "volume": 0.8},
    "shotgun": {"freq": 150, "wave": "square", "decay": 0.3, "volume": 1.0},
    "rifle": {"freq": 440, "wave": "sine", "decay": 0.2, "volume": 0.9},
    "laser": {"freq": 880, "wave": "sine", "decay": 0.5, "volume": 0.7, "mod_freq": 15},
    "rocket": {"freq": 200, "wave": "square", "decay": 0.8, "volume": 0.9, "trail": True},
}

# Sword swing parameters
SWORD_SWING_PARAMS = {
    "swing": {"freq_start": 500, "freq_end": 200, "wave": "sine", "duration": 0.4, "volume": 0.6},
    "hit": {"freq": 330, "wave": "square", "decay": 0.1, "volume": 0.9},
}

# Magic/energy parameters
MAGIC_PARAMS = {
    "mana_gain": {"freq": 660, "wave": "sine", "decay": 0.2, "volume": 0.5},
    "spell_cast": {"freq": 440, "wave": "sine", "mod_freq": 8, "decay": 1.0, "volume": 0.8},
}

# UI parameters
UI_PARAMS = {
    "coin": {"freq": 880, "wave": "sine", "duration": 0.2, "volume": 0.7, "fade": True},
    "damage": {"freq": 220, "wave": "noise", "decay": 0.1, "volume": 0.8},
    "menu_select": {"freq": 1000, "wave": "sine", "duration": 0.1, "volume": 0.6},
}


# ============================================================================
# Audio Effect Processing
# ============================================================================

def apply_envelope(signal, decay, fade_out=False):
    """Apply ADSR envelope to signal."""
    length = len(signal)
    # Attack
    attack_len = int(length * 0.01)
    attack = np.ones(attack_len)
    # Decay
    decay_len = int(length * decay)
    decay_curve = np.linspace(1, 0, decay_len)
    # Sustain + Release
    sustain_len = length - attack_len - decay_len
    if sustain_len > 0:
        sustain = np.ones(sustain_len)
    else:
        sustain = np.array([])
    # Release (if needed)
    if fade_out:
        release_len = min(int(length * 0.1), length - attack_len - decay_len - sustain_len)
        if release_len > 0:
            release_curve = np.linspace(1, 0, release_len)
        else:
            release_curve = np.array([])
    else:
        release_curve = np.array([])

    # Combine
    result = np.concatenate([attack, decay_curve, sustain])
    if len(result) < length:
        result = np.concatenate([result, release_curve])
    if len(result) > length:
        result = result[:length]

    return result * 0.8  # Normalize


def apply_low_pass_filter(signal, cutoff_freq, sample_rate=SAMPLE_RATE):
    """Simple first-order IIR low-pass filter."""
    dt = 1.0 / sample_rate
    tau = 1.0 / (2 * np.pi * cutoff_freq)
    alpha = dt / (tau + dt)
    filtered = np.zeros(len(signal))
    for i in range(1, len(signal)):
        filtered[i] = alpha * signal[i] + (1 - alpha) * filtered[i - 1]
    return filtered


# ============================================================================
# Sound Generator Class
# ============================================================================

class SoundGenerator:
    def __init__(self, sample_rate=SAMPLE_RATE, bit_depth=BIT_DEPTH):
        self.sample_rate = sample_rate
        self.bit_depth = bit_depth
        self.audio_format = "PCM_16BIT"

    def generate_sound(self, sound_type, params=None):
        """Generate a sound effect by type."""
        if params is None:
            params = {}

        # Determine sound parameters
        if sound_type in WEAPON_FIRE_PARAMS:
            return self._generate_weapon_fire(sound_type, WEAPON_FIRE_PARAMS[sound_type])
        elif sound_type in SWORD_SWING_PARAMS:
            return self._generate_sword_sound(sound_type, SWORD_SWING_PARAMS[sound_type])
        elif sound_type in MAGIC_PARAMS:
            return self._generate_magic_sound(sound_type, MAGIC_PARAMS[sound_type])
        elif sound_type in UI_PARAMS:
            return self._generate_ui_sound(sound_type, UI_PARAMS[sound_type])
        else:
            return self._generate_custom_sound(sound_type, params)

    def _generate_weapon_fire(self, sound_type, params):
        """Generate weapon fire sound."""
        wave_type = params.get("wave", "sine")
        freq = params.get("freq", 440)
        decay = params.get("decay", 0.3)
        volume = params.get("volume", 0.5)
        mod_freq = params.get("mod_freq", 0)

        # Base wave
        if wave_type == "sine":
            wave = generate_sine_wave(freq, DURATION, self.sample_rate)
        elif wave_type == "square":
            wave = generate_square_wave(freq, DURATION, self.sample_rate)
        elif wave_type == "noise":
            wave = generate_noise(DURATION, self.sample_rate)
        else:
            wave = generate_sine_wave(freq, DURATION, self.sample_rate)

        # Apply volume
        wave = wave * volume

        # Apply decay/envelope
        wave = apply_envelope(wave, decay, fade_out=True)

        # Pitch modulation for laser/energy sounds
        if mod_freq > 0:
            t = np.linspace(0, DURATION, len(wave))
            mod = 1 + 0.3 * np.sin(2 * np.pi * mod_freq * t)
            wave = wave * mod

        # Add trailer/echo for rocket
        if sound_type == "rocket" and params.get("trail", False):
            echo_len = int(self.sample_rate * 0.3)
            echo = np.zeros(echo_len)
            for i in range(min(echo_len, len(wave))):
                echo[i] = wave[i] * 0.3 * (1 - i / echo_len)
            wave = np.concatenate([wave, echo])

        # Convert to 16-bit PCM
        wave_int16 = np.int16(wave * 32767)
        return wave_int16

    def _generate_sword_sound(self, sound_type, params):
        """Generate sword swing/hit sound."""
        if sound_type == "swing":
            freq_start = params.get("freq_start", 500)
            freq_end = params.get("freq_end", 200)
            wave_type = params.get("wave", "sine")
            duration = params.get("duration", 0.4)
            volume = params.get("volume", 0.6)

            # Sweeping frequency
            t = np.linspace(0, duration, int(self.sample_rate * duration), endpoint=False)
            if wave_type == "sine":
                freq_curve = np.linspace(freq_start, freq_end, len(t))
                wave = np.sin(2 * np.pi * freq_curve * t)
            else:
                wave = np.sign(np.sin(2 * np.pi * freq_curve * t))

            wave = wave * volume
            wave = apply_envelope(wave, 0.2, fade_out=True)

            wave_int16 = np.int16(wave * 32767)
            return wave_int16

        elif sound_type == "hit":
            freq = params.get("freq", 330)
            decay = params.get("decay", 0.1)
            volume = params.get("volume", 0.9)

            wave = generate_sine_wave(freq, 0.2, self.sample_rate)
            wave = wave * volume
            wave = apply_envelope(wave, decay, fade_out=True)

            wave_int16 = np.int16(wave * 32767)
            return wave_int16

    def _generate_magic_sound(self, sound_type, params):
        """Generate magic/energy sound."""
        freq = params.get("freq", 440)
        wave_type = params.get("wave", "sine")
        mod_freq = params.get("mod_freq", 0)
        decay = params.get("decay", 0.5)
        volume = params.get("volume", 0.8)

        if wave_type == "sine":
            wave = generate_sine_wave(freq, DURATION, self.sample_rate)
        else:
            wave = generate_noise(DURATION, self.sample_rate)

        wave = wave * volume

        # Tremolo/modulation
        if mod_freq > 0:
            t = np.linspace(0, DURATION, len(wave))
            mod = 1 + 0.5 * np.sin(2 * np.pi * mod_freq * t)
            wave = wave * mod

        wave = apply_envelope(wave, decay, fade_out=True)

        wave_int16 = np.int16(wave * 32767)
        return wave_int16

    def _generate_ui_sound(self, sound_type, params):
        """Generate UI sound effects."""
        freq = params.get("freq", 1000)
        wave_type = params.get("wave", "sine")
        duration = params.get("duration", 0.3)
        volume = params.get("volume", 0.5)
        fade = params.get("fade", False)

        if wave_type == "sine":
            wave = generate_sine_wave(freq, duration, self.sample_rate)
        else:
            wave = generate_noise(duration, self.sample_rate)

        wave = wave * volume

        if fade:
            # Fade out
            fade_len = int(len(wave) * 0.1)
            fade_curve = np.linspace(1, 0, fade_len)
            wave[-fade_len:] = wave[-fade_len:] * fade_curve

        wave_int16 = np.int16(wave * 32767)
        return wave_int16

    def _generate_custom_sound(self, sound_type, params):
        """Generate custom sound with given parameters."""
        freq = params.get("freq", 440)
        duration = params.get("duration", 0.5)
        wave_type = params.get("wave", "sine")

        if wave_type == "sine":
            wave = generate_sine_wave(freq, duration, self.sample_rate)
        elif wave_type == "square":
            wave = generate_square_wave(freq, duration, self.sample_rate)
        elif wave_type == "noise":
            wave = generate_noise(duration, self.sample_rate)
        else:
            wave = generate_sine_wave(freq, duration, self.sample_rate)

        wave = wave * params.get("volume", 0.5)
        wave = apply_envelope(wave, params.get("decay", 0.3), fade_out=True)

        wave_int16 = np.int16(wave * 32767)
        return wave_int16

    def save_wav(self, audio_data, filename):
        """Save audio data as 16-bit WAV file."""
        # Ensure correct format
        if audio_data.dtype != np.int16:
            audio_data = np.int16(audio_data * 32767 / max(np.max(np.abs(audio_data)), 1))

        # Write WAV file
        with open(filename, "wb") as f:
            # RIFF header
            f.write(b"RIFF")
            f.write(struct.pack("<I", 36 + len(audio_data) * 2))  # File size - 8
            f.write(b"WAVE")
            # fmt chunk
            f.write(b"fmt ")
            f.write(struct.pack("<I", 16))  # Subchunk1Size
            f.write(struct.pack("<H", 1))   # Audio format (PCM)
            f.write(struct.pack("<H", 1))   # Num channels (mono)
            f.write(struct.pack("<I", self.sample_rate))  # Sample rate
            f.write(struct.pack("<I", self.sample_rate * 2))  # Byte rate
            f.write(struct.pack("<H", 2))   # Block align
            f.write(struct.pack("<H", self.bit_depth))  # Bits per sample
            # Data chunk
            f.write(b"data")
            f.write(struct.pack("<I", len(audio_data) * 2))  # Subchunk2Size
            audio_data.tofile(f)

        print(f"  Saved WAV: {filename} ({len(audio_data)} samples)")


# ============================================================================
# Main Generation Functions
# ============================================================================

def generate_all_sounds():
    """Generate all game sound effects."""
    print("Generating all sound effects...")
    gen = SoundGenerator()

    sounds = []

    # Weapon sounds
    print("\n[Weapons]")
    for wtype in ["pistol", "shotgun", "rifle", "laser", "rocket"]:
        sound = gen.generate_sound(wtype)
        filename = os.path.join(OUTPUT_DIR, f"sfx_{wtype}.wav")
        gen.save_wav(sound, filename)
        sounds.append(f"sfx_{wtype}.wav")

    # Sword sounds
    print("\n[Sword]")
    for stype in ["swing", "hit"]:
        sound = gen.generate_sound(stype)
        filename = os.path.join(OUTPUT_DIR, f"sfx_sword_{stype}.wav")
        gen.save_wav(sound, filename)
        sounds.append(f"sfx_sword_{stype}.wav")

    # Magic sounds
    print("\n[Magic]")
    for mtype in ["mana_gain", "spell_cast"]:
        sound = gen.generate_sound(mtype)
        filename = os.path.join(OUTPUT_DIR, f"sfx_{mtype}.wav")
        gen.save_wav(sound, filename)
        sounds.append(f"sfx_{mtype}.wav")

    # UI sounds
    print("\n[UI]")
    for uitype in ["coin", "damage", "menu_select"]:
        sound = gen.generate_sound(uitype)
        filename = os.path.join(OUTPUT_DIR, f"sfx_{uitype}.wav")
        gen.save_wav(sound, filename)
        sounds.append(f"sfx_{uitype}.wav")

    # Additional atmospheric sounds
    print("\n[Atmospheric]")
    for atm in ["barrel_explosion", "powerup", "footstep", "jump"]:
        # Generate generic sound with specific freq
        params = {"freq": 300 + ord(atm[0]) * 20 % 800, "wave": "mixed", "duration": 0.4}
        if atm == "footstep":
            params = {"freq": 150, "wave": "noise", "duration": 0.1, "volume": 0.5}
        elif atm == "jump":
            params = {"freq": 500, "wave": "sine", "duration": 0.2, "volume": 0.6}
        sound = gen.generate_sound(atm, params)
        filename = os.path.join(OUTPUT_DIR, f"sfx_{atm}.wav")
        gen.save_wav(sound, filename)
        sounds.append(f"sfx_{atm}.wav")

    print(f"\nGenerated {len(sounds)} sound effects")
    return 0


# ============================================================================
# Main
# ============================================================================

def main():
    print("=" * 60)
    print("Soul Knight PSP-3008 - Audio Generator")
    print("=" * 60)

    generate_all_sounds()

    print("\nDone! Audio files generated in src/audio/data/")
    return 0


if __name__ == "__main__":
    sys.exit(main())