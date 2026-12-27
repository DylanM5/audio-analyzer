#include "analysis.h"
#include "config.h"
#include "microphone.h"
#include <arm_math.h> // fft
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>

#define OFFSET_MSG_ID 4
#define OFFSET_TIMESTAMP 12
#define OFFSET_SAMPLE_RATE 20
#define OFFSET_FFT_SIZE 24
#define OFFSET_BIN_COUNT 26
#define OFFSET_MAGNITUDES 28

#define PACKET_SZ 1056

LOG_MODULE_REGISTER(audio_analyzer, LOG_LEVEL_INF);

// msgq

struct audio_data {
    uint64_t msg_id;
    uint64_t timestamp;
    void *buffer;
    size_t buffer_size;
};

K_MSGQ_DEFINE_STATIC(audio_msgq, sizeof(struct audio_data), MSGQ_SZ, 1);
K_MSGQ_DEFINE_STATIC(spectrum_msgq, sizeof(struct spectrum_data), MSGQ_SZ, 1);

void capture_thread(void *unused1, void *unused2, void *unused3) {
    int ret = init_mic();
    if (ret < 0) {
        LOG_ERR("Microphone initialization failed: %d", ret);
        return;
    }

    ret = start_mic();
    if (ret < 0) {
        LOG_ERR("Microphone start failed: %d", ret);
        return;
    }

    uint64_t id = 0;
    // uint32_t start = k_uptime_get_32();
    uint32_t dropped = 0;

    while (1) {
        void *buffer;
        size_t size;

        ret = read_mic(&buffer, &size);

        if (ret < 0) {
            LOG_ERR("Read failed: %d", ret);
            break;
        }

        struct audio_data data = {id++, k_uptime_get(), buffer, size};
        if (k_msgq_put(&audio_msgq, &data, K_NO_WAIT) != 0) {
            ++dropped;
            release_mic(buffer);
        }

        // uint32_t end = k_uptime_get_32();
        // if (end - start >= 1000U) {
        //     LOG_INF("Dropped blocks: %u", dropped);
        //     dropped = 0;
        //     start = end;
        // }
    }

    stop_mic();
}

void processing_thread(void *unused1, void *unused2, void *unused3) {
    static struct audio_data data;
    static struct spectrum_data spec_data;
    // int interval = 0;
    int dropped = 0;

    if (init_analysis() != ARM_MATH_SUCCESS) {
        LOG_ERR("FFT initialization failed");
        return;
    }

    while (1) {
        k_msgq_get(&audio_msgq, &data, K_FOREVER);
        // uint64_t latency = k_uptime_get() - data.timestamp;
        // uint32_t start = k_cycle_get_32();

        assert(data.buffer_size / sizeof(int16_t) == SAMPLES_PER_BLOCK);
        analyze_block(data.buffer, spec_data.magnitudes);

        spec_data.msg_id = data.msg_id;
        spec_data.timestamp = data.timestamp;

        if (k_msgq_put(&spectrum_msgq, &spec_data, K_NO_WAIT) != 0)
            ++dropped;

        release_mic(data.buffer);
    }
}

const struct device *const uart_dev = DEVICE_DT_GET_ONE(zephyr_cdc_acm_uart);

void transmission_thread(void *unused1, void *unused2, void *unused3) {
    static struct spectrum_data data;
    static uint8_t packet[PACKET_SZ];

    if (!device_is_ready(uart_dev)) {
        LOG_ERR("CDC ACM device not ready");
        return;
    }

    while (1) {
        k_msgq_get(&spectrum_msgq, &data, K_FOREVER);
        memcpy(packet, "SPEC", OFFSET_MSG_ID);
        sys_put_le64(data.msg_id, packet + OFFSET_MSG_ID);
        sys_put_le64(data.timestamp, packet + OFFSET_TIMESTAMP);
        sys_put_le32(SAMPLE_RATE, packet + OFFSET_SAMPLE_RATE);
        sys_put_le16(FFT_SIZE, packet + OFFSET_FFT_SIZE);
        sys_put_le16(FFT_BIN_COUNT, packet + OFFSET_BIN_COUNT);
        memcpy(packet + OFFSET_MAGNITUDES, data.magnitudes, sizeof(data.magnitudes));

        for (size_t i = 0; i < sizeof(packet); ++i)
            uart_poll_out(uart_dev, packet[i]);
    }
}

K_THREAD_DEFINE(capture_tid, 1024, capture_thread, NULL, NULL, NULL, 1, 0, 0);
K_THREAD_DEFINE(processing_tid, 1024, processing_thread, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(transmission_tid, 1024, transmission_thread, NULL, NULL, NULL, 8, 0, 0);

int main(void) { return 0; }
