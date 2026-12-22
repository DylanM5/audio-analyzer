#include "microphone.h"
#include <errno.h>
#include <zephyr/audio/dmic.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#define SAMPLE_RATE 16000
#define SAMPLE_BIT_WIDTH 16
#define SAMPLES_PER_BLOCK 512
#define PDM_CTL_IDX 0
#define BYTES_PER_SAMPLE (SAMPLE_BIT_WIDTH / 8)
#define BLOCK_SIZE (SAMPLES_PER_BLOCK * BYTES_PER_SAMPLE)
#define BLOCK_COUNT 4
#define SLAB_ALIGN 4
#define READ_TIMEOUT 1000

LOG_MODULE_REGISTER(microphone, LOG_LEVEL_INF);

K_MEM_SLAB_DEFINE_STATIC(mem_slab, BLOCK_SIZE, BLOCK_COUNT, SLAB_ALIGN);

static const struct device *const dmic_dev = DEVICE_DT_GET(DT_ALIAS(dmic0));

int init_mic(void) {
    if (!device_is_ready(dmic_dev)) {
        LOG_ERR("%s is not ready", dmic_dev->name);
        return -ENODEV;
    }

    static struct pcm_stream_cfg stream = {
        .pcm_width = SAMPLE_BIT_WIDTH,
        .pcm_rate = SAMPLE_RATE,
        .block_size = BLOCK_SIZE,
        .mem_slab = &mem_slab,
    };

    static struct dmic_cfg cfg = {
        .io =
            {
                /* These fields can be used to limit the PDM clock
                 * configurations that the driver is allowed to use
                 * to those supported by the microphone.
                 */
                .min_pdm_clk_freq = 1000000,
                .max_pdm_clk_freq = 3500000,
                .min_pdm_clk_dc = 40,
                .max_pdm_clk_dc = 60,
            },
        .streams = &stream,
        .channel =
            {
                .req_num_streams = 1,
                .req_num_chan = 1,
            },
    };

    cfg.channel.req_chan_map_lo = dmic_build_channel_map(0, PDM_CTL_IDX, PDM_CHAN_LEFT);
    return dmic_configure(dmic_dev, &cfg);
}

int start_mic(void) { return dmic_trigger(dmic_dev, DMIC_TRIGGER_START); }

int read_mic(void **buffer, size_t *size) { return dmic_read(dmic_dev, 0, buffer, size, READ_TIMEOUT); }

void release_mic(void *buffer) { k_mem_slab_free(&mem_slab, buffer); }

int stop_mic(void) { return dmic_trigger(dmic_dev, DMIC_TRIGGER_STOP); }
