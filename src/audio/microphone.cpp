
#include "microphone.h"

#include <Arduino.h>
#include <driver/i2s_std.h>
#include <esp_err.h>

// ==========================================
// INMP441 CONFIGURATION
// ==========================================

#define MIC_BCLK       16
#define MIC_WS         15
#define MIC_DATA       17

#define MIC_SAMPLE_RATE 16000
#define MIC_PORT        I2S_NUM_0

#define MIC_BUFFER_SIZE 256

static i2s_chan_handle_t micRxHandle = nullptr;
static bool micReady = false;


// ==========================================
// INITIALIZATION
// ==========================================

bool micInit() {

    if (micReady) {
        return true;
    }

    Serial.println();
    Serial.println("========== INMP441 INIT ==========");

    i2s_chan_config_t chanConfig =
        I2S_CHANNEL_DEFAULT_CONFIG(
            MIC_PORT,
            I2S_ROLE_MASTER
        );

    chanConfig.auto_clear = true;

    esp_err_t result = i2s_new_channel(
        &chanConfig,
        nullptr,
        &micRxHandle
    );

    if (result != ESP_OK) {

        Serial.printf(
            "[MIC] Channel error: %s\n",
            esp_err_to_name(result)
        );

        return false;
    }

    i2s_std_config_t stdConfig = {};

    stdConfig.clk_cfg =
        I2S_STD_CLK_DEFAULT_CONFIG(
            MIC_SAMPLE_RATE
        );

    stdConfig.slot_cfg =
        I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_MONO
        );

    // INMP441 L/R = GND
    // Gunakan kanal LEFT.
    stdConfig.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    stdConfig.gpio_cfg.mclk = I2S_GPIO_UNUSED;

    stdConfig.gpio_cfg.bclk =
        (gpio_num_t)MIC_BCLK;

    stdConfig.gpio_cfg.ws =
        (gpio_num_t)MIC_WS;

    stdConfig.gpio_cfg.dout = I2S_GPIO_UNUSED;

    stdConfig.gpio_cfg.din =
        (gpio_num_t)MIC_DATA;

    stdConfig.gpio_cfg.invert_flags.mclk_inv = false;
    stdConfig.gpio_cfg.invert_flags.bclk_inv = false;
    stdConfig.gpio_cfg.invert_flags.ws_inv = false;

    result = i2s_channel_init_std_mode(
        micRxHandle,
        &stdConfig
    );

    if (result != ESP_OK) {

        Serial.printf(
            "[MIC] Configuration error: %s\n",
            esp_err_to_name(result)
        );

        i2s_del_channel(micRxHandle);
        micRxHandle = nullptr;

        return false;
    }

    result = i2s_channel_enable(
        micRxHandle
    );

    if (result != ESP_OK) {

        Serial.printf(
            "[MIC] Enable error: %s\n",
            esp_err_to_name(result)
        );

        i2s_del_channel(micRxHandle);
        micRxHandle = nullptr;

        return false;
    }

    micReady = true;

    Serial.println("[MIC] INMP441 READY");
    Serial.println("[MIC] Channel: LEFT");
    Serial.println("[MIC] Sample rate: 16000 Hz");
    Serial.println("=================================");

    return true;
}


// ==========================================
// READ MICROPHONE
// ==========================================

bool micRead(
    int16_t *buffer,
    size_t samples,
    size_t &samplesRead
) {

    samplesRead = 0;

    if (
        !micReady ||
        buffer == nullptr ||
        samples == 0
    ) {
        return false;
    }

    static int32_t rawBuffer[MIC_BUFFER_SIZE];

    while (samplesRead < samples) {

        size_t remaining = samples - samplesRead;

        size_t count =
            remaining > MIC_BUFFER_SIZE
            ? MIC_BUFFER_SIZE
            : remaining;

        size_t bytesRead = 0;

        esp_err_t result = i2s_channel_read(
            micRxHandle,
            rawBuffer,
            count * sizeof(int32_t),
            &bytesRead,
            1000
        );

        if (result != ESP_OK) {

            Serial.printf(
                "[MIC] Read error: %s\n",
                esp_err_to_name(result)
            );

            return samplesRead > 0;
        }

        size_t received =
            bytesRead / sizeof(int32_t);

        if (received == 0) {
            continue;
        }

        for (size_t i = 0; i < received; i++) {

            // INMP441: 24-bit data in 32-bit slot.
            // Ambil 16-bit bagian paling signifikan.
            int32_t value = rawBuffer[i] >> 16;

            buffer[samplesRead + i] =
                (int16_t)value;
        }

        samplesRead += received;
    }

    return true;
}


// ==========================================
// STOP MICROPHONE
// ==========================================

void micStop() {

    if (!micReady) {
        return;
    }

    i2s_channel_disable(
        micRxHandle
    );

    i2s_del_channel(
        micRxHandle
    );

    micRxHandle = nullptr;
    micReady = false;

    Serial.println("[MIC] STOPPED");
}
