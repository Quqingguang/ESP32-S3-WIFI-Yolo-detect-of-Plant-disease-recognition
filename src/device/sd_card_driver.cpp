/*
 * sd_card_driver.cpp - SD 卡驱动实现（使用 SdFat 库）
 * 使用独立 SPI 总线（FSPI），频率 400kHz 保证兼容性
 */

#include "sd_card_driver.h"
#include "../include/pin_config.h"

// 引脚定义（根据实际硬件）
#define SD_SCLK  12
#define SD_MISO  13
#define SD_MOSI  11
#define SD_CS    21

SDCardDriver::SDCardDriver() : mounted(false), sdSPI(FSPI) {}

SDCardDriver::~SDCardDriver() {
    if (mounted) {
        sdFat.end();
    }
}

bool SDCardDriver::begin() {
    Serial.println("[SD Card] Initializing...");

    // 释放引脚，拉高 LCD CS
    pinMode(SD_SCLK, INPUT);
    pinMode(SD_MISO, INPUT);
    pinMode(SD_MOSI, INPUT);
    pinMode(LCD_CS, OUTPUT);
    digitalWrite(LCD_CS, HIGH);
    delay(10);
    
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
    delay(10);

    // 80 个时钟脉冲唤醒 SD 卡
    pinMode(SD_SCLK, OUTPUT);
    pinMode(SD_MOSI, OUTPUT);
    pinMode(SD_MISO, INPUT);
    digitalWrite(SD_CS, HIGH);
    digitalWrite(SD_MOSI, HIGH);
    for (int i = 0; i < 80; i++) {
        digitalWrite(SD_SCLK, HIGH);
        delayMicroseconds(5);
        digitalWrite(SD_SCLK, LOW);
        delayMicroseconds(5);
    }
    delay(10);

    // 初始化 FSPI
    sdSPI.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
    sdSPI.setFrequency(400000);
    sdSPI.setDataMode(SPI_MODE0);
    sdSPI.setBitOrder(MSBFIRST);
    delay(10);

    // 尝试初始化（仅 2 次快速尝试）
    bool ok = sdFat.begin(SdSpiConfig(SD_CS, DEDICATED_SPI, SD_SCK_MHZ(0.4), &sdSPI));
    if (!ok) {
        sdSPI.setFrequency(250000);
        ok = sdFat.begin(SdSpiConfig(SD_CS, DEDICATED_SPI, SD_SCK_MHZ(0.25), &sdSPI));
    }

    if (!ok) {
        Serial.printf("[SD Card] Init FAILED (err=%d)\n", sdFat.card()->errorCode());
        mounted = false;
        return false;
    }

    mounted = true;
    Serial.printf("[SD Card] OK - %llu MB\n", totalBytes() / (1024 * 1024));

    // 初始化完成后立即缓存文件列表（此时 SPI 总线空闲）
    refreshCache();

    return true;
}

// ==================== 文件操作 ====================

bool SDCardDriver::openFile(const char *path, const char *mode) {
    if (!mounted) return false;
    oflag_t flags = O_RDONLY;
    if (strcmp(mode, "r") == 0) {
        flags = O_RDONLY;
    } else if (strcmp(mode, "w") == 0) {
        flags = O_WRONLY | O_CREAT | O_TRUNC;
    } else if (strcmp(mode, "a") == 0) {
        flags = O_WRONLY | O_CREAT | O_APPEND;
    } else if (strcmp(mode, "r+") == 0) {
        flags = O_RDWR;
    }
    FatFile file;
    return file.open(path, flags);
}

bool SDCardDriver::writeFile(const char *path, uint8_t *data, size_t len) {
    if (!mounted) return false;
    FatFile file;
    if (!file.open(path, O_WRONLY | O_CREAT | O_TRUNC)) return false;
    size_t written = file.write(data, len);
    file.close();
    return (written == len);
}
    
bool SDCardDriver::appendFile(const char *path, uint8_t *data, size_t len) {
    if (!mounted) return false;
    FatFile file;
    if (!file.open(path, O_WRONLY | O_CREAT | O_APPEND)) return false;
    size_t written = file.write(data, len);
    file.close();
    return (written == len);
}

bool SDCardDriver::deleteFile(const char *path) {
    if (!mounted) return false;
    return sdFat.remove(path);
}

bool SDCardDriver::exists(const char *path) {
    if (!mounted) return false;
    return sdFat.exists(path);
}

bool SDCardDriver::createDir(const char *path) {
    if (!mounted) return false;
    return sdFat.mkdir(path);
}

bool SDCardDriver::removeDir(const char *path) {
    if (!mounted) return false;
    return sdFat.rmdir(path);
}

uint64_t SDCardDriver::totalBytes() {
    if (!mounted) return 0;
    return (uint64_t)sdFat.card()->sectorCount() * 512;
}

uint64_t SDCardDriver::usedBytes() {
    if (!mounted) return 0;
    uint32_t freeClusters = sdFat.freeClusterCount();
    uint32_t totalClusters = sdFat.clusterCount();
    if (totalClusters == 0) return 0;
    uint64_t usedClusters = totalClusters - freeClusters;
    return usedClusters * sdFat.bytesPerCluster();
}

uint64_t SDCardDriver::freeBytes() {
    if (!mounted) return 0;
    return totalBytes() - usedBytes();
}

bool SDCardDriver::saveJPG(const char *filename, uint8_t *jpgData, size_t len) {
    if (!mounted || !jpgData || len == 0) return false;
    if (!exists("/photos")) createDir("/photos");
    char fullPath[64];
    snprintf(fullPath, sizeof(fullPath), "/photos/%s", filename);
    return writeFile(fullPath, jpgData, len);
}

void SDCardDriver::printInfo() {
    if (!mounted) { Serial.println("[SD Card] Not mounted"); return; }
    
    cid_t cid;
    csd_t csd;
    if (sdFat.card()->readCID(&cid) && sdFat.card()->readCSD(&csd)) {
        Serial.printf("[SD Card] Manufacturer ID: 0x%02X\n", cid.mid);
        Serial.printf("[SD Card] OEM ID: %c%c\n", cid.oid[0], cid.oid[1]);
        char mfgName[6] = {0};
        for (int i = 0; i < 5; i++) mfgName[i] = cid.pnm[i];
        Serial.printf("[SD Card] Product: %s\n", mfgName);
        Serial.printf("[SD Card] Revision: %d.%d\n", cid.prv >> 4, cid.prv & 0x0F);
        Serial.printf("[SD Card] Serial: %lu\n", cid.psn());
    }
    
    uint64_t total = totalBytes();
    uint64_t free = freeBytes();
    uint64_t used = usedBytes();
    Serial.printf("[SD Card] Total: %llu MB, Used: %llu MB, Free: %llu MB\n",
                  total / (1024 * 1024), used / (1024 * 1024), free / (1024 * 1024));
    
    uint8_t cardType = sdFat.card()->type();
    Serial.printf("[SD Card] Card type: ");
    switch (cardType) {
        case SD_CARD_TYPE_SD1:  Serial.println("SD1"); break;
        case SD_CARD_TYPE_SD2:  Serial.println("SD2"); break;
        case SD_CARD_TYPE_SDHC: Serial.println("SDHC/SDXC"); break;
        default:                Serial.println("Unknown"); break;
    }
}

String SDCardDriver::listDir(const char *path) {
    String result;
    if (!mounted) return String("SD not mounted");
    
    FatFile dir;
    FatFile file;
    
    if (!dir.open(path)) return String("Cannot open: ") + path;
    
    while (file.openNext(&dir, O_RDONLY)) {
        char fileName[64];
        file.getName(fileName, sizeof(fileName));
        result += fileName;
        result += " (";
        result += file.fileSize();
        result += " bytes)\n";
        file.close();
    }
    dir.close();
    return result;
}

// ==================== 缓存管理 ====================

bool SDCardDriver::refreshCache() {
    sdFileListCache = "";
    cacheValid = false;

    if (!mounted) {
        sdFileListCache = "SD not mounted";
        return false;
    }

    // 注意：此函数会访问 SPI 总线，只能在初始化时或非 LVGL 刷新时调用
    sdFileListCache = listDir("/");
    cacheValid = true;
    Serial.printf("[SD Card] Cache refreshed (%d bytes)\n", sdFileListCache.length());
    return true;
}
