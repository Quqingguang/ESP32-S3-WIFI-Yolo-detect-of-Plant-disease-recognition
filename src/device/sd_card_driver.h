/*
 * sd_card_driver.h - SD 卡驱动（使用 SdFat 库，兼容老旧 SD 卡）
 */

#ifndef SD_CARD_DRIVER_H
#define SD_CARD_DRIVER_H

#include <Arduino.h>
#include <SPI.h>
#include <SdFat.h>

class SDCardDriver {
public:
    SDCardDriver();
    ~SDCardDriver();

    bool begin();
    bool isMounted() { return mounted; }
    
    // 文件操作
    bool openFile(const char *path, const char *mode = "r");
    bool writeFile(const char *path, uint8_t *data, size_t len);
    bool appendFile(const char *path, uint8_t *data, size_t len);
    bool deleteFile(const char *path);
    bool exists(const char *path);
    
    // 目录操作
    bool createDir(const char *path);
    bool removeDir(const char *path);
    
    // 大小信息
    uint64_t totalBytes();
    uint64_t usedBytes();
    uint64_t freeBytes();
    
    // 图片保存
    bool saveJPG(const char *filename, uint8_t *jpgData, size_t len);
    
    // 目录列表（便于自检）
    String listDir(const char *path = "/");
    
    // ----- 缓存机制（避免 SPI 总线冲突）-----
    // 在 begin() 初始化完成后预读取根目录文件列表
    // Setup 页面通过 getCachedFileList() 获取，不会触发 SPI 操作
    bool refreshCache();                      // 重新读取 SD 卡（需要 SPI 总线）
    String getCachedFileList() const { return sdFileListCache; }
    bool isCacheValid() const { return cacheValid; }
    
    // 获取 SD 卡信息
    void printInfo();

private:
    bool mounted;
    SdFat sdFat;               // SdFat 文件系统对象
    SPIClass sdSPI;            // 独立 SPI 总线，不共用 LCD 的 SPI
    
    // 缓存字段
    String sdFileListCache;    // 根目录文件列表缓存
    bool cacheValid;           // 缓存是否有效
};

#endif // SD_CARD_DRIVER_H
