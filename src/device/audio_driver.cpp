/*
 * audio_driver.cpp - 音频驱动实现
 * 
 * ICS43434 (MIC) 和 MAX98357 (Speaker) 共用 BCLK=41, LRC=42
 * 使用互斥锁确保不同时使用 I2S 总线
 */

#include "audio_driver.h"
#include "../include/pin_config.h"
#include "../include/system_config.h"

static SemaphoreHandle_t i2sMutex = NULL;  // 全局 I2S 互斥锁

AudioDriver::AudioDriver() 
    : micInitialized(false), spkInitialized(false),
      micRunning(false), spkRunning(false), listening(false),
      micPort(I2S_NUM_0), spkPort(I2S_NUM_1),
      speechCallback(nullptr), audioTaskHandle(nullptr) 
{
    if (i2sMutex == NULL) {
        i2sMutex = xSemaphoreCreateMutex();
    }
}

AudioDriver::~AudioDriver() {
    listening = false;
    if (audioTaskHandle) {
        vTaskDelete(audioTaskHandle);
        audioTaskHandle = nullptr;
    }
    stopMic();
    stopSpeaker();
    
    if (spkInitialized) {
        i2s_driver_uninstall(spkPort);
        spkInitialized = false;
    }
    if (micInitialized) {
        i2s_driver_uninstall(micPort);
        micInitialized = false;
    }
}

void AudioDriver::configureMicI2S() {
    // 如果扬声器已安装，先停止并卸载，避免引脚冲突
    if (spkInitialized) {
        if (spkRunning) {
            i2s_stop(spkPort);
            spkRunning = false;
        }
        i2s_driver_uninstall(spkPort);
        spkInitialized = false;
        delay(10);
    }
    
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = true,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_MIC_BCLK,
        .ws_io_num = I2S_MIC_LRC,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_MIC_DOUT
    };
    
    esp_err_t err = i2s_driver_install(micPort, &i2s_config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[Audio] MIC I2S install error: %d\n", err);
        return;
    }
    err = i2s_set_pin(micPort, &pin_config);
    if (err != ESP_OK) {
        Serial.printf("[Audio] MIC I2S set pin error: %d\n", err);
    }
    i2s_set_clk(micPort, AUDIO_SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);
    micInitialized = true;
}

void AudioDriver::configureSpkI2S() {
    // 如果麦克风已安装，先停止并卸载，避免引脚冲突
    if (micInitialized) {
        if (micRunning) {
            i2s_stop(micPort);
            micRunning = false;
        }
        i2s_driver_uninstall(micPort);
        micInitialized = false;
        delay(10);
    }
    
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = true,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_SPK_BCLK,
        .ws_io_num = I2S_SPK_LRC,
        .data_out_num = I2S_SPK_DIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    
    esp_err_t err = i2s_driver_install(spkPort, &i2s_config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[Audio] SPK I2S install error: %d\n", err);
        return;
    }
    err = i2s_set_pin(spkPort, &pin_config);
    if (err != ESP_OK) {
        Serial.printf("[Audio] SPK I2S set pin error: %d\n", err);
    }
    i2s_set_clk(spkPort, AUDIO_SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);
    spkInitialized = true;
}

bool AudioDriver::begin() {
    // 只初始化扬声器，MIC 在 startListening() 时再切换
    configureSpkI2S();
    
    Serial.println("[Audio] Audio driver initialized");
    return true;
}

bool AudioDriver::startMic() {
    if (!micInitialized) {
        // 如果扬声器占用了引脚，先卸载它
        if (spkInitialized) {
            i2s_driver_uninstall(spkPort);
            spkInitialized = false;
            spkRunning = false;
        }
        configureMicI2S();
    }
    if (!micInitialized) return false;
    
    if (!micRunning) {
        esp_err_t err = i2s_start(micPort);
        if (err == ESP_OK) {
            micRunning = true;
            Serial.println("[Audio] MIC started");
        } else {
            Serial.printf("[Audio] MIC start error: %d\n", err);
        }
    }
    return micRunning;
}

bool AudioDriver::stopMic() {
    if (micRunning && micInitialized) {
        i2s_stop(micPort);
        micRunning = false;
        Serial.println("[Audio] MIC stopped");
    }
    return true;
}

int AudioDriver::readMicData(int16_t *buffer, size_t samples) {
    if (!micRunning || !micInitialized) return 0;
    
    size_t bytesRead = 0;
    // 使用有限超时避免永久阻塞
    esp_err_t err = i2s_read(micPort, buffer, samples * sizeof(int16_t), &bytesRead, pdMS_TO_TICKS(100));
    
    if (err != ESP_OK) {
        return 0;
    }
    
    return bytesRead / sizeof(int16_t);
}

bool AudioDriver::startSpeaker() {
    // 扬声器功能暂禁用
    return false;
}

bool AudioDriver::stopSpeaker() {
    if (spkRunning && spkInitialized) {
        i2s_stop(spkPort);
        spkRunning = false;
    }
    return true;
}

bool AudioDriver::playData(int16_t *data, size_t samples) {
    // 扬声器功能暂禁用
    return false;
}

void AudioDriver::generateTone(int16_t *buffer, size_t samples, uint16_t freq) {
    for (size_t i = 0; i < samples; i++) {
        float t = (float)i / AUDIO_SAMPLE_RATE;
        buffer[i] = (int16_t)(sinf(2 * M_PI * freq * t) * 16000);
    }
}

bool AudioDriver::playTone(uint16_t frequency, uint16_t duration_ms) {
    // 扬声器功能暂禁用（与 HSPI 硬件资源冲突）
    return false;
}

bool AudioDriver::playBeep() {
    return playTone(1000, 200);
}

void AudioDriver::startListening() {
    // 由于 MIC 和扬声器共用 I2S 引脚且硬件存在兼容问题，
    // 录音功能暂时禁用，仅标记状态
    Serial.println("[Audio] MIC recording disabled - hardware conflict");
    listening = true;
}

void AudioDriver::stopListening() {
    listening = false;
    if (audioTaskHandle) {
        vTaskDelete(audioTaskHandle);
        audioTaskHandle = nullptr;
    }
    stopMic();
}

void AudioDriver::speak(const char *text) {
    // 语音合成功能暂禁用（与 HSPI 硬件资源冲突）
    Serial.printf("[Audio] Speaking(disabled): %s\n", text);
}
