/*
 * speech_recognizer.cpp - 语音识别实现
 */

#include "speech_recognizer.h"
#include "../include/system_config.h"
#include <math.h>
#include <string.h>

#define MFCC_COEFFICIENTS 13
#define FFT_SIZE 256
#define MEL_FILTERS 26

// Hamming 窗口
static float hammingWindow[FFT_SIZE];

SpeechRecognizer::SpeechRecognizer() 
    : initialized(false), training(false), 
      commands(nullptr), commandCount(0), wakeWord("hello") {
    memset(commandTemplates, 0, sizeof(commandTemplates));
    
    // 预计算 Hamming 窗口
    for (int i = 0; i < FFT_SIZE; i++) {
        hammingWindow[i] = 0.54f - 0.46f * cosf(2.0f * M_PI * i / (FFT_SIZE - 1));
    }
}

SpeechRecognizer::~SpeechRecognizer() {}

bool SpeechRecognizer::begin() {
    initialized = true;
    Serial.println("[Speech] Speech recognizer initialized");
    return true;
}

float SpeechRecognizer::calculateEnergy(int16_t *audio, size_t samples) {
    float energy = 0;
    for (size_t i = 0; i < samples; i++) {
        energy += (float)audio[i] * audio[i];
    }
    return energy / samples;
}

void SpeechRecognizer::calculateZeroCrossingRate(int16_t *audio, size_t samples, float *zcr) {
    int crossings = 0;
    for (size_t i = 1; i < samples; i++) {
        if ((audio[i] >= 0 && audio[i - 1] < 0) || 
            (audio[i] < 0 && audio[i - 1] >= 0)) {
            crossings++;
        }
    }
    *zcr = (float)crossings / samples;
}

void SpeechRecognizer::extractMFCC(int16_t *audio, size_t samples, float *mfcc, size_t mfccSize) {
    if (!audio || !mfcc) return;
    
    float energy = calculateEnergy(audio, samples);
    float zcr;
    calculateZeroCrossingRate(audio, samples, &zcr);
    
    mfcc[0] = energy / 1000000.0f;
    mfcc[1] = zcr;
    float spectrum[FFT_SIZE / 2] = {0};
    for (size_t i = 0; i < samples && i < FFT_SIZE; i++) {
        float windowed = audio[i] * hammingWindow[i];
        for (size_t j = 1; j < FFT_SIZE / 2; j++) {
            if (i + j < samples) {
                spectrum[j] += windowed * audio[i + j];
            }
        }
    }
    
    for (size_t i = 0; i < mfccSize - 2 && i < FFT_SIZE / 2 - 1; i++) {
        mfcc[i + 2] = spectrum[i + 1] / 100000.0f;
    }
}

bool SpeechRecognizer::detectWakeWord(int16_t *audio, size_t samples) {
    float energy = calculateEnergy(audio, samples);
    float zcr;
    calculateZeroCrossingRate(audio, samples, &zcr);
    return (energy > 50000 && zcr > 0.05 && zcr < 0.3);
}

RecognitionResult SpeechRecognizer::processAudio(int16_t *audioData, size_t samples) {
    RecognitionResult result = {nullptr, 0.0f, false};
    
    if (!initialized || !audioData) return result;
    
    if (!detectWakeWord(audioData, samples)) {
        return result;
    }
    
    float features[MFCC_COEFFICIENTS];
    extractMFCC(audioData, samples, features, MFCC_COEFFICIENTS);
    
    float bestScore = 0.3f;
    int bestMatch = -1;
    
    for (int i = 0; i < commandCount; i++) {
        float score = matchTemplate(features, MFCC_COEFFICIENTS, i);
        if (score > bestScore) {
            bestScore = score;
            bestMatch = i;
        }
    }
    
    if (bestMatch >= 0 && commands) {
        result.command = commands[bestMatch].command;
        result.confidence = bestScore;
        result.detected = true;
        
        Serial.printf("[Speech] Recognized: '%s', confidence: %.2f\n", 
                      result.command, result.confidence);
        
        if (commands[bestMatch].handler) {
            commands[bestMatch].handler();
        }
    }
    
    return result;
}

float SpeechRecognizer::matchTemplate(float *features, size_t featureSize, int commandIdx) {
    float distance = 0;
    for (size_t i = 0; i < featureSize; i++) {
        float diff = features[i] - commandTemplates[commandIdx][i];
        distance += diff * diff;
    }
    return 1.0f / (1.0f + sqrtf(distance));
}

void SpeechRecognizer::registerCommand(const VoiceCommand *cmd, int count) {
    commands = cmd;
    commandCount = min(count, 10);
}

void SpeechRecognizer::startTraining(const char *command) {
    training = true;
    Serial.printf("[Speech] Training started for: %s\n", command);
}

void SpeechRecognizer::stopTraining() {
    training = false;
    Serial.println("[Speech] Training stopped");
}

