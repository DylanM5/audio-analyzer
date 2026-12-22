#include "microphone.h"
#include <inttypes.h>
#include <stdlib.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/random/random.h>

#define MSGQ_SZ 8

LOG_MODULE_REGISTER(audio_analyzer, LOG_LEVEL_INF);

// led
static const struct gpio_dt_spec red = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec blue = GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios);

void toggle_blue(void) {
    if (!gpio_is_ready_dt(&blue))
        return;

    gpio_pin_toggle_dt(&blue);
}

void toggle_red(void) {
    if (!gpio_is_ready_dt(&red))
        return;

    gpio_pin_toggle_dt(&red);
}

// msgq
struct data_item_type {
    uint32_t msg_id;
    uint64_t timestamp;
    int16_t sample;
};

K_MSGQ_DEFINE_STATIC(msgq, sizeof(struct data_item_type), MSGQ_SZ, 1);

void acquisition_thread(void *unused1, void *unused2, void *unused3) {
    init_mic();
    start_mic();
    int interval = 0;

    while (1) {
        void *buffer;
        size_t size;

        int ret = read_mic(&buffer, &size);

        if (ret < 0) {
            LOG_ERR("Read failed: %d", ret);
            break;
        }

        // stats
        const int16_t *samples = buffer;
        size_t sample_count = size / sizeof(int16_t);

        int16_t min = INT16_MAX;
        int16_t max = INT16_MIN;
        int32_t peak = 0;

        for (int i = 0; i < sample_count; ++i) {
            int16_t curr = samples[i];
            if (curr < min)
                min = curr;
            if (curr > max)
                max = curr;

            if (abs(curr) > peak)
                peak = abs(curr);
        }

        if (++interval == 10) {
            interval = 0;
            LOG_INF("Min: %d | Max: %d | Peak: %d", min, max, peak);
        }

        release_mic(buffer);
    }

    stop_mic();
}

void producer_thread(void *unused1, void *unused2, void *unused3) {
    uint32_t id = 0;

    while (1) {
        /* create data item to send (e.g. measurement, timestamp, ...) */
        struct data_item_type data = {id, k_uptime_get(), sys_rand16_get()};
        ++id;

        /* send data to consumers */
        if (k_msgq_put(&msgq, &data, K_NO_WAIT) != 0) {
            LOG_WRN("Queue full");
            toggle_red();
        }

        /* data item was successfully added to message queue */
        else {
            LOG_INF("Message added: %u", data.msg_id);
            toggle_blue();
        }
        k_sleep(K_MSEC(200));
    }
}

void consumer_thread(void *unused1, void *unused2, void *unused3) {
    struct data_item_type data;
    while (1) {
        /* read a data item by peeking into the queue */
        k_msgq_get(&msgq, &data, K_FOREVER);
        uint64_t latency = k_uptime_get() - data.timestamp;
        LOG_INF("ID: %" PRIu32 " | Sample: %i | Latency: %" PRIu64 " ms", data.msg_id, data.sample, latency);
        k_sleep(K_MSEC(500));
    }
}

// K_THREAD_DEFINE(producer_tid, 1024, producer_thread, NULL, NULL, NULL, 5, 0, 0);
// K_THREAD_DEFINE(consumer_tid, 1024, consumer_thread, NULL, NULL, NULL, 2, 0, 0);
K_THREAD_DEFINE(acquisition_tid, 1024, acquisition_thread, NULL, NULL, NULL, 2, 0, 0);

int main(void) {
    // gpio_pin_configure_dt(&blue, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_toggle_dt(&blue);

    // gpio_pin_configure_dt(&red, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_toggle_dt(&red);
    return 0;
}
