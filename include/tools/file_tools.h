#ifndef FILE_TOOLS_H
#define FILE_TOOLS_H

#include <Arduino.h>
#include <SPIFFS.h>
#include <SD.h>
#include <FS.h>
#include "mcp_server.h"

struct FileInfo {
    String name;
    String path;
    size_t size;
    bool isDirectory;
    time_t lastModified;
};

struct StorageInfo {
    size_t totalBytes;
    size_t usedBytes;
    size_t freeBytes;
    uint8_t percentUsed;
    bool mounted;
    String type;
};

class FileTools {
private:
    static bool spiffsInitialized;
    static bool sdInitialized;
    static File uploadFile;
    static String currentPath;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument listFiles(const JsonDocument& params);
    static JsonDocument readFile(const JsonDocument& params);
    static JsonDocument writeFile(const JsonDocument& params);
    static JsonDocument appendFile(const JsonDocument& params);
    static JsonDocument deleteFile(const JsonDocument& params);
    static JsonDocument renameFile(const JsonDocument& params);
    static JsonDocument createDirectory(const JsonDocument& params);
    static JsonDocument deleteDirectory(const JsonDocument& params);
    static JsonDocument getFileInfo(const JsonDocument& params);
    static JsonDocument getStorageInfo(const JsonDocument& params);
    static JsonDocument formatStorage(const JsonDocument& params);
    static JsonDocument copyFile(const JsonDocument& params);
    static JsonDocument moveFile(const JsonDocument& params);
    static JsonDocument downloadFile(const JsonDocument& params);
    static JsonDocument uploadFile(const JsonDocument& params);
    static JsonDocument exists(const JsonDocument& params);
    
    // Helper functions
    static FS& getFileSystem(const String& path);
    static String getAbsolutePath(const String& path);
    static bool isSDPath(const String& path);
    static StorageInfo getStorageStats(FS& fs, const String& type);
    static void listDirectory(FS& fs, const String& dirname, JsonArray& files, bool recursive);
    static bool copyFileContent(File& src, File& dst);
    static String getMimeType(const String& filename);
    static bool initSPIFFS();
    static bool initSD();
};

#endif // FILE_TOOLS_H