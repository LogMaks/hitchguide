
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"

// =================================================
// GALACTIC GUIDE
// Audio Test 003
// ESP32-S3 N16R8 + MAX98357A
// ESP-IDF 5.5.6
// =================================================

#define SAMPLE_RATE     16000
#define BLOCK_FRAMES    160

#define PIN_BCLK        GPIO_NUM_15
#define PIN_LRC         GPIO_NUM_16
#define PIN_DOUT        GPIO_NUM_17

static const char *TAG = "GUIDE_AUDIO";

static i2s_chan_handle_t tx = NULL;

// 32-bit stereo audio buffer
static int32_t audio_buffer[BLOCK_FRAMES * 2];

// 1000 Hz sine wave at 16000 Hz sample rate
static const int16_t sine_table[16] = {
         0,   3827,   7071,   9239,
     10000,   9239,   7071,   3827,
         0,  -3827,  -7071,  -9239,
    -10000,  -9239,  -7071,  -3827
};

// =================================================
// I2S INITIALIZATION
// =================================================

static void audio_init(void)
{
    i2s_chan_config_t channel_config =
        I2S_CHANNEL_DEFAULT_CONFIG(
            I2S_NUM_0,
            I2S_ROLE_MASTER
        );

    ESP_ERROR_CHECK(
        i2s_new_channel(
            &channel_config,
            &tx,
            NULL
        )
    );

    i2s_std_config_t config = {

        .clk_cfg =
            I2S_STD_CLK_DEFAULT_CONFIG(
                SAMPLE_RATE
            ),

        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
                I2S_DATA_BIT_WIDTH_32BIT,
                I2S_SLOT_MODE_STEREO
            ),

        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = PIN_BCLK,
            .ws   = PIN_LRC,
            .dout = PIN_DOUT,
            .din  = I2S_GPIO_UNUSED,

            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false
            }
        }
    };

    ESP_ERROR_CHECK(
        i2s_channel_init_std_mode(
            tx,
            &config
        )
    );

    ESP_ERROR_CHECK(
        i2s_channel_enable(tx)
    );

    ESP_LOGI(TAG, "I2S initialized");
}

// =================================================
// AUDIO BUFFER
// =================================================

static void prepare_tone(void)
{
    for (int i = 0; i < BLOCK_FRAMES; i++) {

        int32_t sample =
            (int32_t)sine_table[i % 16] * 65536;

        // Left channel
        audio_buffer[2 * i] = sample;

        // Right channel
        audio_buffer[2 * i + 1] = sample;
    }
}

static void prepare_silence(void)
{
    memset(
        audio_buffer,
        0,
        sizeof(audio_buffer)
    );
}

// =================================================
// I2S TRANSMISSION
// =================================================

static void audio_send(int blocks)
{
    for (int i = 0; i < blocks; i++) {

        size_t bytes_written = 0;

        ESP_ERROR_CHECK(
            i2s_channel_write(
                tx,
                audio_buffer,
                sizeof(audio_buffer),
                &bytes_written,
                1000
            )
        );

        if (bytes_written != sizeof(audio_buffer)) {

            ESP_LOGE(
                TAG,
                "Incomplete write: %zu / %zu",
                bytes_written,
                sizeof(audio_buffer)
            );

            ESP_ERROR_CHECK(ESP_FAIL);
        }
    }
}

// =================================================
// MAIN APPLICATION
// =================================================

void app_main(void)
{
    ESP_LOGI(TAG, "========================");
    ESP_LOGI(TAG, "GALACTIC GUIDE");
    ESP_LOGI(TAG, "Audio Test 003");
    ESP_LOGI(TAG, "========================");

    audio_init();

    ESP_LOGI(TAG, "BCLK: GPIO15");
    ESP_LOGI(TAG, "LRC:  GPIO16");
    ESP_LOGI(TAG, "DIN:  GPIO17");

    ESP_LOGI(TAG, "Sample rate: 16000 Hz");
    ESP_LOGI(TAG, "Resolution: 32 bit");
    ESP_LOGI(TAG, "Channels: 2");
    ESP_LOGI(TAG, "Tone frequency: 1000 Hz");

    // Initial 500 ms of silence
    prepare_silence();
    audio_send(50);

    while (1) {

        // 1 second of audio
        ESP_LOGI(TAG, "TONE ON");

        prepare_tone();
        audio_send(100);

        // 2 seconds of silence
        ESP_LOGI(TAG, "TONE OFF");

        prepare_silence();
        audio_send(200);
    }
}
