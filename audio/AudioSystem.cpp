/*
 * audio/AudioSystem.cpp - PSP-3008 Audio System Implementation
 * 
 * Handles hardware MP3 decoding via Media Engine and software mixer.
 */

#include "AudioSystem.hpp"

// Define SIZE_MAX if not defined
#ifndef SIZE_MAX
    #define SIZE_MAX (~0u)
#endif

/* ------------------------------------------------------- */
/* Global audio system allocation                        */
/* ------------------------------------------------------- */

AudioSystem* g_audio_system = nullptr;

/* ------------------------------------------------------- */
/• AudioSystem Constructor                             */
/* ------------------------------------------------------- */
AudioSystem::AudioSystem() {
    /* Zero-initialize all channels */
    memset(m_channels, 0, sizeof(m_channels));
    memset(m_mixer_buffer, 0, sizeof(m_mixer_buffer));
}

/* ------------------------------------------------------- */
/• AudioSystem Destructor                              */
/* ------------------------------------------------------- */
AudioSystem::~AudioSystem() {
    shutdown();
}

/* ------------------------------------------------------- */
/• Initialize hardware MP3 decoder and software mixer    */
/* ------------------------------------------------------- */
bool AudioSystem::init() {
    /* Initialize PSP Media Engine for MP3 decoding */
    // sceMP3init(&m_mp3_decoder);
    
    /* Initialize all channels to STOPPED state */
    for (int i = 0; i < AUDIO_MAX_CHANNELS; ++i) {
        m_channels[i].mp3_data = nullptr;
        m_channels[i].mp3_size = 0;
        m_channels[i].status = Mp3Status::STOPPED;
        m_channels[i].volume = 1.0f;
        m_channels[i].pitch = 1.0f;
        m_channels[i].pan = 0.0f;
    }
    
    m_mp3_status = Mp3Status::STOPPED;
    return true;
}

/* ------------------------------------------------------- */
/• Shut down audio system                              */
/* ------------------------------------------------------- */
void AudioSystem::shutdown() {
    /* Stop all channels */
    for (int i = 0; i < AUDIO_MAX_CHANNELS; ++i) {
        stopM3(i);
    }
    
    /* Delete decoder */
    // sceMP3term(&m_mp3_decoder);
    
    m_mp3_status = Mp3Status::STOPPED;
}

/* ------------------------------------------------------- */
/* Play MP3 file from data.pak                         */
/* ------------------------------------------------------- */
int AudioSystem::playMp3(const std::string& filename, int channel, bool looping) {
    if (channel < 0 || channel >= AUDIO_MAX_CHANNELS) return -1;
    
    /* Lock mutex */
    std::lock_guard<std::mutex> lock(m_mutex);
    
    /* If channel already playing, stop it first */
    if (m_channels[channel].status == Mp3Status::PLAYING) {
        stopMp3(channel);
    }
    
    /* Look up file in PAK system */
    // std::vector<uint8_t> data;
    // if (!g_pakSystem->read(filename, data)) {
    //     return -1;  /* File not found in data.pak */
    // }
    
    /* Decode MP3 using hardware Media Engine */
    // //sceMP3decodestart(&m_mp3_decoder, data.data(), data.size());
    
    /* Set channel parameters */
    m_channels[channel].mp3_data = nullptr;  /* Would point to decoded data */
    m_channels[channel].mp3_size = 0;
    m_channels[channel].status = Mp3Status::PLAYING;
    m_channels[channel].looping = looping;
    
    /* Release mutex */
    
    return channel;
}

/* ------------------------------------------------------- */
/• Stop MP3 playback on channel                        */
/* ------------------------------------------------------- */
void AudioSystem::stopMp3(int channel) {
    if (channel < 0 || channel >= AUDIO_MAX_CHANNELS) return;
    
    std::lock_guard<std::mutex> lock(m_mutex);
    
    m_channels[channel].status = Mp3Status::STOPPED;
    if (m_channels[channel].mp3_data) {
        // sceFree(m_channels[channel].mp3_data);
        m_channels[channel].mp3_data = nullptr;
        m_channels[channel].mp3_size = 0;
    }
}

/* ------------------------------------------------------- */
/• Set pause state                                   */
/* ------------------------------------------------------- */
void AudioSystem::setMp3Pause(int channel, bool pause) {
    if (channel < 0 || channel >= AUDIO_MAX_CHANNELS) return;
    
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_channels[channel].status == Mp3Status::PLAYING) {
        m_channels[channel].status = pause ? Mp3Status::PAUSED : Mp3Status::PLAYING;
    }
}

/* ------------------------------------------------------- */
/• Play SFX (sample) from RAM                          */
/* ------------------------------------------------------- */
int AudioSystem::playSfx(const int16_t* samples, size_t sample_count, int channel, bool looping) {
    if (channel < 0 || channel >= AUDIO_MAX_CHANNELS) return -1;
    if (!samples || sample_count == 0) return -1;
    
    std::lock_guard<std::mutex> lock(m_mutex);
    
    /* Find free channel or reuse specified one */
    int ch = channel;
    if (channel < 0) {
        /* Find first free channel */
        for (ch = 0; ch < AUDIO_MAX_CHANNELS; ++ch) {
            if (m_channels[ch].status == Mp3Status::STOPPED) {
                break;
            }
        }
        if (ch >= AUDIO_MAX_CHANNELS) return -1;  /* No free channels */
    }
    
    /* Set up channel */
    m_channels[ch].status = Mp3Status::PLAYING;
    m_channels[ch].looping = looping;
    
    /* Apply pitch shift if needed (placeholder - actual implementation 
    would use resampling or the PSP DSP) */
    float pitch = m_channels[ch].pitch;
    
    /* Apply panning */
    float pan = m_channels[ch].pan;
    
    /* Simple sample mixing into global buffer */
    size_t mix_pos = 0;
    for (size_t i = 0; i < sample_count && mix_pos < AUDIO_BUFFER_SIZE; ++i) {
        int16_t sample = samples[i];
        
        /* Apply pitch shift (placeholder) */
        /* Would use actual resampling here */
        
        /* Apply panning - separate left/right channels */
        float left_gain = 1.0f + pan;  /* -1.0 to 1.0 -> 0.0 to 2.0 */
        float right_gain = 1.0f - pan;
        
        /* Clip gains */
        if (left_gain > 2.0f) left_gain = 2.0f;
        if (right_gain > 2.0f) right_gain = 2.0f;
        if (left_gain < 0.0f) left_gain = 0.0f;
        if (right_gain < 0.0f) right_gain = 0.0f;
        
        /* Add to mixer buffer (interleaved stereo: left, right, left, right...) */
        if (mix_pos * 2 < AUDIO_BUFFER_SIZE * 2) {
            m_mixer_buffer[mix_pos * 2] += static_cast<int16_t>(
                sample * left_gain * m_channels[ch].volume);
        }
        if (mix_pos * 2 + 1 < AUDIO_BUFFER_SIZE * 2) {
            m_mixer_buffer[mix_pos * 2 + 1] += static_cast<int16_t>(
                sample * right_gain * m_channels[ch].volume);
        }
        mix_pos++;
    }
    
    return ch;
}

/* ------------------------------------------------------- */
/• Set global volume                                 */
/* ------------------------------------------------------- */
void AudioSystem::setGlobalVolume(float volume) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (int i = 0; i < AUDIO_MAX_CHANNELS; ++i) {
        m_channels[i].volume = volume;
    }
}

/* ------------------------------------------------------- */
/• Set global pitch                                  */
/* ------------------------------------------------------- */
void AudioSystem::setGlobalPitch(float pitch) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (int i = 0; i < AUDIO_MAX_CHANNELS; ++i) {
        m_channels[i].pitch = pitch;
    }
}

/* ------------------------------------------------------- */
/• Update - call each frame                          */
/* ------------------------------------------------------- */
void AudioSystem::update() {
    /* Reset mixer buffer */
    memset(m_mixer_buffer, 0, sizeof(m_mixer_buffer));
    
    /* Mix all active channels */
    for (int i = 0; i < AUDIO_MAX_CHANNELS; ++i) {
        if (m_channels[i].status == Mp3Status::PLAYING) {
            /* Would mix channel data into m_mixer_buffer */
            /* In production would interface with actual audio hardware */
        }
    }
    
    /* Update MP3 decoder status */
    // m_mp3_status = /*sceMP3getstatus(&m_mp3_decoder)*/;
}

/* ========================================================================= */
/* End of AudioSystem.cpp                              */
/* ========================================================================= */
