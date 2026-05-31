/*
 * audio_driver.h - 音频驱动（MIC + 扬声器）
 * MIC: ICS43434 (I2S 输入)
 * SPK: MAX98357 (I2S 输出)
 */

#ifndef AUDIO_DRIVER_H
#define AUDIO_DRIVER_H

#include <Arduino.h>
#include "driver/i2s.h"

// 音频缓冲区大小
#define AUDIO_BUF_SIZE       512
#define AUDIO_SAMPLE_RATE    16000

// 语音识别结果回调
typedef void (*SpeechResultCallback)(const char *text, int confidence);

class AudioDriver {
public:
    AudioDriver();
    ~AudioDriver();

    bool begin();
    
    // MIC 操作
    bool startMic();
    bool stopMic();
    int readMicData(int16_t *buffer, size_t samples);
    bool isMicRunning() { return micRunning; }
    
    // 扬声器操作
    bool startSpeaker();
    bool stopSpeaker();
    bool playData(int16_t *data, size_t samples);
    bool playTone(uint16_t frequency, uint16_t duration_ms);
    bool playBeep();
    bool isSpeakerRunning() { return spkRunning; }
    
    // 语音识别
    void startListening();
    void stopListening();
    void setSpeechCallback(SpeechResultCallback cb) { speechCallback = cb; }
    
    // TTS 语音合成（简单提示音/文本播放）
    void speak(const char *text);

private:
    bool micInitialized;
    bool spkInitialized;
    bool micRunning;
    bool spkRunning;
    bool listening;
    
    i2s_port_t micPort;
    i2s_port_t spkPort;
    
    SpeechResultCallback speechCallback;
    TaskHandle_t audioTaskHandle;
    
    // I2S 配置
    void configureMicI2S();
    void configureSpkI2S();
    
    // 音频处理任务
    static void audioProcessingTask(void *arg);
    
    // 简单的 G.711 A-law/μ-law 解码（用于 TTS）
    void generateTone(int16_t *buffer, size_t samples, uint16_t freq);
};

#endif // AUDIO_DRIVER_H
