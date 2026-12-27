#ifndef ANALYSIS_H
#define ANALYSIS_H

#include "config.h"
#include <arm_math.h>
#include <stdint.h>

struct spectrum_data {
    uint64_t msg_id;
    uint64_t timestamp;
    float32_t magnitudes[FFT_BIN_COUNT];
};

arm_status init_analysis(void);
void analyze_block(const int16_t *samples, float32_t *magnitudes);

#endif
