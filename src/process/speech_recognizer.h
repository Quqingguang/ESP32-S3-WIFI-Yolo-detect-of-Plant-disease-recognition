/*
 * speech_recognizer.h - 语音识别模块
 * 基于简单关键词识别（后续可接入 TensorFlow Lite Micro）
 */

#ifndef SPEECH_RECOGNIZER_H
#define SPEECH_RECOGNIZER_H

#include <Arduino.h>

// 命令词定义
typedef struct {
    const char *command;
    const char *action;
    void (*handler)(void);
} VoiceCommand;

// 识别结果
typedef struct {
    const char *command;
    float confidence;
    bool detected;
} RecognitionResult;

class SpeechRecognizer {
public:
    SpeechRecognizer();
    ~SpeechRecognizer();

    bool begin();
    RecognitionResult processAudio(int16_t *audioData, size_t samples);
    
    // 注册命令
    void registerCommand(const VoiceCommand *cmd, int count);
    
    // 获取支持的命令列表
    int getCommandCount() { return commandCount; }
    const VoiceCommand* getCommands() { return commands; }
    
    // 训练/学习模式（采集语音样本）
    void startTraining(const char *command);
    void stopTraining();
    bool isTraining() { return training; }

private:
    bool initialized;
    bool training;
    const VoiceCommand *commands;
    int commandCount;
    
    // 音频特征提取
    void extractMFCC(int16_t *audio, size_t samples, float *mfcc, size_t mfccSize);
    float calculateEnergy(int16_t *audio, size_t samples);
    void calculateZeroCrossingRate(int16_t *audio, size_t samples, float *zcr);
    
    // 简单的模板匹配
    float matchTemplate(float *features, size_t featureSize, int commandIdx);
    
    // 预定义的命令模板特征（需要实际训练）
    float commandTemplates[10][13];  // 10 命令 x 13 MFCC 系数
    
    // 简单的关键词检测
    bool detectWakeWord(int16_t *audio, size_t samples);
    const char *wakeWord;
};

#endif // SPEECH_RECOGNIZER_H
