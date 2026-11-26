#include "speaker.h"
#include "../character/jancok.h"

#include <driver/i2s_std.h>
#include <esp_err.h>

// MAX98357A
#define SPEAKER_BCLK 38
#define SPEAKER_LRC  39
#define SPEAKER_DIN  40

#define SPEAKER_SAMPLE_RATE 16000
#define SPEAKER_PORT I2S_NUM_1

static i2s_chan_handle_t speakerTxHandle = nullptr;
static bool speakerReady = false;

bool speakerInit() {

    if (speakerReady) {
        return true;
    }

    i2s_chan_config_t chanConfig =
        I2S_CHANNEL_DEFAULT_CONFIG(
            SPEAKER_PORT,
            I2S_ROLE_MASTER
        );

    chanConfig.auto_clear = true;

    esp_err_t result = i2s_new_channel(
        &chanConfig,
        &speakerTxHandle,
        nullptr
    );

    if (result != ESP_OK) {
        Serial.printf("SPEAKER channel error: %s\n",
                      esp_err_to_name(result));
        return false;
    }

    i2s_std_config_t stdConfig = {};

    stdConfig.clk_cfg =
        I2S_STD_CLK_DEFAULT_CONFIG(SPEAKER_SAMPLE_RATE);

    stdConfig.slot_cfg =
        I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_16BIT,
            I2S_SLOT_MODE_STEREO
        );

    stdConfig.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    stdConfig.gpio_cfg.bclk = (gpio_num_t)SPEAKER_BCLK;
    stdConfig.gpio_cfg.ws = (gpio_num_t)SPEAKER_LRC;
    stdConfig.gpio_cfg.dout = (gpio_num_t)SPEAKER_DIN;
    stdConfig.gpio_cfg.din = I2S_GPIO_UNUSED;

    stdConfig.gpio_cfg.invert_flags.mclk_inv = false;
    stdConfig.gpio_cfg.invert_flags.bclk_inv = false;
    stdConfig.gpio_cfg.invert_flags.ws_inv = false;

    result = i2s_channel_init_std_mode(
        speakerTxHandle,
        &stdConfig
    );

    if (result != ESP_OK) {
        Serial.printf("SPEAKER config error: %s\n",
                      esp_err_to_name(result));

        i2s_del_channel(speakerTxHandle);
        speakerTxHandle = nullptr;

        return false;
    }

    result = i2s_channel_enable(speakerTxHandle);

    if (result != ESP_OK) {
        Serial.printf("SPEAKER enable error: %s\n",
                      esp_err_to_name(result));

        i2s_del_channel(speakerTxHandle);
        speakerTxHandle = nullptr;

        return false;
    }

    speakerReady = true;

    Serial.println("MAX98357A READY - NEW I2S");

    return true;
}

bool speakerPlay(
    const int16_t *buffer,
    size_t samples
) {

    if (!speakerReady || buffer == nullptr || samples == 0) {
        return false;
    }

    static int16_t stereoBuffer[512];

    size_t position = 0;

    while (position < samples) {
        jancokUpdate();

        size_t count = samples - position;

        if (count > 256) {
            count = 256;
        }

        for (size_t i = 0; i < count; i++) {

            int16_t sample = buffer[position + i];

            stereoBuffer[i * 2] = sample;
            stereoBuffer[i * 2 + 1] = sample;
        }

        size_t bytesWritten = 0;

        esp_err_t result = i2s_channel_write(
            speakerTxHandle,
            stereoBuffer,
            count * 2 * sizeof(int16_t),
            &bytesWritten,
            1000
        );

        if (result != ESP_OK || bytesWritten == 0) {
            return false;
        }

        position += bytesWritten / (2 * sizeof(int16_t));
    }

    return true;
}

void speakerStop() {

    if (!speakerReady) {
        return;
    }

    i2s_channel_disable(speakerTxHandle);
    i2s_del_channel(speakerTxHandle);

    speakerTxHandle = nullptr;
    speakerReady = false;

    Serial.println("SPEAKER STOPPED");
}
