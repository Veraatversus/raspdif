#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

// Simple program to generate a 440 Hz sine wave WAV and attempt to play it
int main(void) {
    const double sample_rate = 48000.0;
    const double freq = 440.0;
    const double duration = 2.0; // seconds
    const int16_t amplitude = 16000;
    const size_t total_samples = (size_t)(sample_rate * duration);

    FILE* f = fopen("build/tone.wav", "wb");
    if (!f) {
        perror("fopen");
        return 1;
    }

    // WAV header (PCM 16-bit mono)
    uint32_t chunk_size = 36 + total_samples * sizeof(int16_t);
    uint16_t audio_format = 1;
    uint16_t num_channels = 1;
    uint32_t byte_rate = (uint32_t)(sample_rate * num_channels * sizeof(int16_t));
    uint16_t block_align = num_channels * sizeof(int16_t);
    uint16_t bits_per_sample = 16;

    fwrite("RIFF", 1, 4, f);
    fwrite(&chunk_size, sizeof(chunk_size), 1, f);
    fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f);

    uint32_t subchunk1_size = 16;
    fwrite(&subchunk1_size, sizeof(subchunk1_size), 1, f);
    fwrite(&audio_format, sizeof(audio_format), 1, f);
    fwrite(&num_channels, sizeof(num_channels), 1, f);
    uint32_t sr = (uint32_t)sample_rate;
    fwrite(&sr, sizeof(sr), 1, f);
    fwrite(&byte_rate, sizeof(byte_rate), 1, f);
    fwrite(&block_align, sizeof(block_align), 1, f);
    fwrite(&bits_per_sample, sizeof(bits_per_sample), 1, f);

    fwrite("data", 1, 4, f);
    uint32_t data_size = (uint32_t)(total_samples * sizeof(int16_t));
    fwrite(&data_size, sizeof(data_size), 1, f);

    for (size_t i = 0; i < total_samples; ++i) {
        double t = (double)i / sample_rate;
        double s = sin(2.0 * M_PI * freq * t);
        int16_t sample = (int16_t)(s * amplitude);
        fwrite(&sample, sizeof(sample), 1, f);
    }

    fclose(f);

    // Try to play via aplay
    if (system("which aplay > /dev/null 2>&1") == 0) {
        system("aplay build/tone.wav");
    } else {
        printf("WAV file written to build/tone.wav. Install 'aplay' or copy the file to a device to play.\n");
    }

    return 0;
}
