#include "analysis.h"
#include "config.h"
#include <math.h>
#include <stddef.h>

#define RFFT 0

static arm_rfft_fast_instance_f32 fft;
static float32_t input[SAMPLES_PER_BLOCK];
static float32_t output[SAMPLES_PER_BLOCK];
static float32_t window[SAMPLES_PER_BLOCK];

arm_status init_analysis(void) {
    for (size_t i = 0; i < SAMPLES_PER_BLOCK; ++i)
        window[i] = 0.5f * (1.0f - cosf(2.0f * PI * i / (SAMPLES_PER_BLOCK - 1)));

    return arm_rfft_fast_init_f32(&fft, FFT_SIZE);
}

void analyze_block(const int16_t *samples, float32_t *magnitudes) {
    int64_t sum = 0;

    for (size_t i = 0; i < SAMPLES_PER_BLOCK; ++i) {
        sum += samples[i];
        input[i] = (float32_t)samples[i];
    }

    float32_t mean = (float32_t)sum / SAMPLES_PER_BLOCK;

    for (size_t i = 0; i < SAMPLES_PER_BLOCK; ++i) {
        input[i] -= mean;
        input[i] *= window[i];
    }

    arm_rfft_fast_f32(&fft, input, output, RFFT);

    for (size_t k = 1; k < FFT_BIN_COUNT - 1; ++k) {
        float32_t real = output[2 * k];
        float32_t imag = output[2 * k + 1];

        magnitudes[k] = sqrtf(real * real + imag * imag);
    }

    magnitudes[0] = fabsf(output[0]);
    magnitudes[FFT_BIN_COUNT - 1] = fabsf(output[1]);
}
