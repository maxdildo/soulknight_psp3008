/*
 * audio.inc - software 8-channel retro SFX mixer rendered into the
 * PSP audio hardware via pspaudiolib (no external WAV files).
 */

#define SFX_QUEUE_MASK 63
static volatile int g_sfxQueue[SFX_QUEUE_MASK + 1];
static volatile int g_sfxHead = 0;
static volatile int g_sfxTail = 0;

enum SfxId {
    SFX_PISTOL = 0, SFX_AK, SFX_SHOTGUN, SFX_LASER, SFX_SLASH, SFX_FLAME,
    SFX_EXPLODE, SFX_COIN, SFX_MANA, SFX_HIT, SFX_HURT, SFX_ENEMY_DIE,
    SFX_CHEST, SFX_DOOR, SFX_SKILL, SFX_PICKUP, SFX_PORTAL, SFX_SPIKE,
    SFX_DASH, SFX_BOSS_ROAR, SFX_WAVE, SFX_PUNCH, SFX_SHIELD_HIT, SFX_CRIT,
    SFX_HEART, SFX_EMPTY, SFX_LEVEL
};

enum WaveKind { WAVE_SQUARE = 0, WAVE_SAW, WAVE_SINE, WAVE_NOISE, WAVE_TRI };

#define AUDIO_VOICES 8
#define AUDIO_RATE 44100.0f

struct Voice {
    uint8_t active;
    uint8_t wave;
    float phase;
    float freq0, freq1;
    float vol, pan;
    float t, dur;
    float duty;
    uint32_t noise;
};

static Voice g_voices[AUDIO_VOICES];
static int g_nextVoice = 0;

static void sfxTrigger(int id) {
    int next = (g_sfxHead + 1) & SFX_QUEUE_MASK;
    if (next == g_sfxTail) return; /* queue full: drop */
    g_sfxQueue[g_sfxHead] = id;
    g_sfxHead = next;
}

static void spawnVoice(int wave, float f0, float f1, float dur, float vol,
                       float pan, float duty = 0.5f) {
    Voice &v = g_voices[g_nextVoice];
    g_nextVoice = (g_nextVoice + 1) % AUDIO_VOICES;
    v.active = 1;
    v.wave = (uint8_t)wave;
    v.phase = 0.0f;
    v.freq0 = f0;
    v.freq1 = f1;
    v.vol = vol;
    v.pan = pan;
    v.t = 0.0f;
    v.dur = dur;
    v.duty = duty;
    v.noise = 0x9E3779B9u + (uint32_t)(g_nextVoice * 7919) + (uint32_t)(f0 * 13.0f);
    if (v.noise == 0) v.noise = 1;
}

static void queueSfxVoices(int id) {
    switch (id) {
        case SFX_PISTOL:
            spawnVoice(WAVE_SQUARE, 720.0f, 180.0f, 0.09f, 0.30f, 0.0f, 0.35f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.05f, 0.22f, 0.0f);
            break;
        case SFX_AK:
            spawnVoice(WAVE_SQUARE, 520.0f, 160.0f, 0.055f, 0.24f, 0.0f, 0.25f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.045f, 0.20f, 0.0f);
            break;
        case SFX_SHOTGUN:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.20f, 0.42f, 0.0f);
            spawnVoice(WAVE_SQUARE, 220.0f, 60.0f, 0.16f, 0.32f, 0.0f, 0.5f);
            break;
        case SFX_LASER:
            spawnVoice(WAVE_SAW, 2400.0f, 420.0f, 0.22f, 0.26f, 0.0f);
            spawnVoice(WAVE_SINE, 1200.0f, 210.0f, 0.22f, 0.18f, 0.0f);
            break;
        case SFX_SLASH:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.16f, 0.28f, -0.2f);
            spawnVoice(WAVE_SAW, 900.0f, 200.0f, 0.14f, 0.16f, 0.2f);
            break;
        case SFX_FLAME:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.18f, 0.22f, 0.1f);
            spawnVoice(WAVE_SINE, 180.0f, 90.0f, 0.16f, 0.18f, -0.1f);
            break;
        case SFX_EXPLODE:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.45f, 0.55f, 0.0f);
            spawnVoice(WAVE_SQUARE, 140.0f, 35.0f, 0.40f, 0.40f, 0.0f, 0.5f);
            break;
        case SFX_COIN:
            spawnVoice(WAVE_SINE, 988.0f, 1319.0f, 0.11f, 0.26f, 0.1f);
            spawnVoice(WAVE_TRI, 1319.0f, 1760.0f, 0.09f, 0.16f, -0.1f);
            break;
        case SFX_MANA:
            spawnVoice(WAVE_SINE, 523.0f, 1046.0f, 0.14f, 0.24f, 0.0f);
            spawnVoice(WAVE_TRI, 784.0f, 1568.0f, 0.12f, 0.14f, 0.0f);
            break;
        case SFX_HIT:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.07f, 0.28f, 0.0f);
            spawnVoice(WAVE_SQUARE, 260.0f, 120.0f, 0.06f, 0.18f, 0.0f, 0.4f);
            break;
        case SFX_HURT:
            spawnVoice(WAVE_SAW, 420.0f, 110.0f, 0.26f, 0.34f, 0.0f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.12f, 0.22f, 0.0f);
            break;
        case SFX_ENEMY_DIE:
            spawnVoice(WAVE_SQUARE, 420.0f, 70.0f, 0.22f, 0.28f, 0.0f, 0.4f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.16f, 0.22f, 0.0f);
            break;
        case SFX_CHEST:
            spawnVoice(WAVE_TRI, 523.0f, 523.0f, 0.10f, 0.26f, 0.0f);
            spawnVoice(WAVE_TRI, 784.0f, 1046.0f, 0.22f, 0.24f, 0.0f);
            break;
        case SFX_DOOR:
            spawnVoice(WAVE_SQUARE, 150.0f, 60.0f, 0.30f, 0.30f, 0.0f, 0.3f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.25f, 0.22f, 0.0f);
            break;
        case SFX_SKILL:
            spawnVoice(WAVE_SAW, 330.0f, 1320.0f, 0.25f, 0.28f, 0.0f);
            spawnVoice(WAVE_SINE, 660.0f, 1980.0f, 0.25f, 0.16f, 0.0f);
            break;
        case SFX_PICKUP:
            spawnVoice(WAVE_SQUARE, 660.0f, 990.0f, 0.10f, 0.24f, 0.0f, 0.3f);
            break;
        case SFX_PORTAL:
            spawnVoice(WAVE_SINE, 300.0f, 1400.0f, 0.55f, 0.28f, 0.0f);
            spawnVoice(WAVE_TRI, 450.0f, 1800.0f, 0.55f, 0.16f, 0.0f);
            break;
        case SFX_SPIKE:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.06f, 0.20f, 0.0f);
            spawnVoice(WAVE_SQUARE, 900.0f, 300.0f, 0.05f, 0.14f, 0.0f, 0.3f);
            break;
        case SFX_DASH:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.16f, 0.26f, 0.0f);
            spawnVoice(WAVE_SINE, 700.0f, 250.0f, 0.16f, 0.18f, 0.0f);
            break;
        case SFX_BOSS_ROAR:
            spawnVoice(WAVE_SAW, 130.0f, 55.0f, 0.75f, 0.42f, 0.0f);
            spawnVoice(WAVE_SQUARE, 78.0f, 42.0f, 0.75f, 0.32f, 0.0f, 0.5f);
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.45f, 0.22f, 0.0f);
            break;
        case SFX_WAVE:
            spawnVoice(WAVE_SQUARE, 440.0f, 440.0f, 0.12f, 0.26f, 0.0f, 0.5f);
            spawnVoice(WAVE_SQUARE, 660.0f, 660.0f, 0.22f, 0.24f, 0.0f, 0.5f);
            break;
        case SFX_PUNCH:
            spawnVoice(WAVE_NOISE, 0.0f, 0.0f, 0.08f, 0.30f, 0.0f);
            spawnVoice(WAVE_SINE, 180.0f, 80.0f, 0.10f, 0.26f, 0.0f);
            break;
        case SFX_SHIELD_HIT:
            spawnVoice(WAVE_TRI, 1200.0f, 500.0f, 0.14f, 0.26f, 0.0f);
            spawnVoice(WAVE_SQUARE, 700.0f, 300.0f, 0.10f, 0.16f, 0.0f, 0.2f);
            break;
        case SFX_CRIT:
            spawnVoice(WAVE_SQUARE, 1400.0f, 700.0f, 0.12f, 0.28f, 0.0f, 0.3f);
            spawnVoice(WAVE_SINE, 1800.0f, 900.0f, 0.16f, 0.20f, 0.0f);
            break;
        case SFX_HEART:
            spawnVoice(WAVE_SINE, 660.0f, 990.0f, 0.16f, 0.25f, 0.0f);
            spawnVoice(WAVE_TRI, 880.0f, 1320.0f, 0.16f, 0.16f, 0.0f);
            break;
        case SFX_EMPTY:
            spawnVoice(WAVE_SQUARE, 160.0f, 130.0f, 0.07f, 0.16f, 0.0f, 0.4f);
            break;
        case SFX_LEVEL:
            spawnVoice(WAVE_TRI, 523.0f, 523.0f, 0.11f, 0.26f, 0.0f);
            spawnVoice(WAVE_TRI, 659.0f, 659.0f, 0.11f, 0.26f, 0.0f);
            spawnVoice(WAVE_TRI, 784.0f, 1046.0f, 0.26f, 0.28f, 0.0f);
            break;
        default: break;
    }
}

static void audioCallback(void *buf, unsigned int samples, void *userdata) {
    (void)userdata;
    int16_t *out = (int16_t *)buf;

    while (g_sfxTail != g_sfxHead) {
        int id = g_sfxQueue[g_sfxTail];
        g_sfxTail = (g_sfxTail + 1) & SFX_QUEUE_MASK;
        queueSfxVoices(id);
    }

    for (unsigned int i = 0; i < samples; ++i) {
        float mixL = 0.0f, mixR = 0.0f;
        for (int vi = 0; vi < AUDIO_VOICES; ++vi) {
            Voice &v = g_voices[vi];
            if (!v.active) continue;
            v.t += 1.0f / AUDIO_RATE;
            if (v.t >= v.dur) { v.active = 0; continue; }
            float u = v.t / v.dur;
            float f = v.freq0 + (v.freq1 - v.freq0) * u;
            v.phase += f / AUDIO_RATE;
            if (v.phase >= 1.0f) v.phase -= floorf(v.phase);
            float s = 0.0f;
            switch (v.wave) {
                case WAVE_SQUARE:
                    s = (v.phase < v.duty) ? 1.0f : -1.0f;
                    break;
                case WAVE_SAW:
                    s = 2.0f * v.phase - 1.0f;
                    break;
                case WAVE_SINE:
                    s = sinf(v.phase * 6.2831853f);
                    break;
                case WAVE_NOISE: {
                    uint32_t n = v.noise;
                    n ^= n << 13; n ^= n >> 17; n ^= n << 5;
                    v.noise = n;
                    s = (float)(int32_t)n * (1.0f / 2147483648.0f);
                    break;
                }
                case WAVE_TRI:
                    s = 4.0f * fabsf(v.phase - 0.5f) - 1.0f;
                    break;
                default: break;
            }
            float attack = v.t * 250.0f;
            if (attack > 1.0f) attack = 1.0f;
            float env = (1.0f - u);
            env = env * env * attack;
            s *= v.vol * env;
            float pan = v.pan;
            if (pan < -1.0f) pan = -1.0f;
            if (pan > 1.0f) pan = 1.0f;
            mixL += s * (0.5f - pan * 0.35f);
            mixR += s * (0.5f + pan * 0.35f);
        }
        if (mixL > 1.0f) mixL = 1.0f;
        if (mixL < -1.0f) mixL = -1.0f;
        if (mixR > 1.0f) mixR = 1.0f;
        if (mixR < -1.0f) mixR = -1.0f;
        out[i * 2 + 0] = (int16_t)(mixL * 30000.0f);
        out[i * 2 + 1] = (int16_t)(mixR * 30000.0f);
    }
}

static void initAudio() {
    for (int i = 0; i < AUDIO_VOICES; ++i) g_voices[i].active = 0;
    pspAudioInit();
    pspAudioSetChannelCallback(0, audioCallback, 0);
}
