#include "tools/file_tools.h"
#include "config.h"
#include <time.h>

bool FileTools::spiffsInitialized = false;
bool FileTools::sdInitialized = false;
File FileTools::uploadFile;
String FileTools::currentPath = "/";

void FileTools::init() {
    // Initialize SPIFFS
    if (!initSPIFFS()) {
        Serial.println("SPIFFS initialization failed");
    }
    
    // Initialize SD card
    if (!initSD()) {
        Serial.println("SD card initialization failed");
    }
}

void FileTools::registerTools() {
    // List files tool
    JsonDocument listParams;
    listParams["path"]["type"] = "string";
    listParams["path"]["default"] = "/";
    listParams["recursive"]["type"] = "boolean";
    listParams["recursive"]["default"] = false;
    listParams["storage"]["type"] = "string";
    listParams["storage"]["enum"] = JsonArray();
    listParams["storage"]["enum"].add("spiffs");
    listParams["storage"]["enum"].add("sd");
    listParams["storage"]["enum"].add("auto");
    listParams["storage"]["default"] = "auto";
    mcpServer.registerTool("file.list", "List files in directory", listParams, listFiles);
    
    // Read file tool
    JsonDocument readParams;
    readParams["path"]["type"] = "string";
    readParams["path"]["required"] = true;
    readParams["encoding"]["type"] = "string";
    readParams["encoding"]["enum"] = JsonArray();
    readParams["encoding"]["enum"].add("text");
    readParams["encoding"]["enum"].add("base64");
    readParams["encoding"]["enum"].add("hex");
    readParams["encoding"]["default"] = "text";
    readParams["maxSize"]["type"] = "integer";
    readParams["maxSize"]["default"] = 10240;
    mcpServer.registerTool("file.read", "Read file contents", readParams, readFile);
    
    // Write file tool
    JsonDocument writeParams;
    writeParams["path"]["type"] = "string";
    writeParams["path"]["required"] = true;
    writeParams["content"]["type"] = "string";
    writeParams["content"]["required"] = true;
    writeParams["encoding"]["type"] = "string";
    writeParams["encoding"]["enum"] = JsonArray();
    writeParams["encoding"]["enum"].add("text");
    writeParams["encoding"]["enum"].add("base64");
    writeParams["encoding"]["enum"].add("hex");
    writeParams["encoding"]["default"] = "text";
    writeParams["createPath"]["type"] = "boolean";
    writeParams["createPath"]["default"] = false;
    mcpServer.registerTool("file.write", "Write content to file", writeParams, writeFile);
    
    // Append file tool
    JsonDocument appendParams;
    appendParams["path"]["type"] = "string";
    appendParams["path"]["required"] = true;
    appendParams["content"]["type"] = "string";
    appendParams["content"]["required"] = true;
    appendParams["encoding"]["type"] = "string";
    appendParams["encoding"]["default"] = "text";
    mcpServer.registerTool("file.append", "Append content to file", appendParams, appendFile);
    
    // Delete file tool
    JsonDocument deleteParams;
    deleteParams["path"]["type"] = "string";
    deleteParams["path"]["required"] = true;
    mcpServer.registerTool("file.delete", "Delete a file", deleteParams, deleteFile);
    
    // Rename file tool
    JsonDocument renameParams;
    renameParams["oldPath"]["type"] = "string";
    renameParams["oldPath"]["required"] = true;
    renameParams["newPath"]["type"] = "string";
    renameParams["newPath"]["required"] = true;
    mcpServer.registerTool("file.rename", "Rename or move a file", renameParams, renameFile);
    
    // Create directory tool
    JsonDocument mkdirParams;
    mkdirParams["path"]["type"] = "string";
    mkdirParams["path"]["required"] = true;
    mkdirParams["recursive"]["type"] = "boolean";
    mkdirParams["recursive"]["default"] = false;
    mcpServer.registerTool("file.mkdir", "Create a directory", mkdirParams, createDirectory);
    
    // Delete directory tool
    JsonDocument rmdirParams;
    rmdirParams["path"]["type"] = "string";
    rmdirParams["path"]["required"] = true;
    rmdirParams["recursive"]["type"] = "boolean";
    rmdirParams["recursive"]["default"] = false;
    mcpServer.registerTool("file.rmdir", "Delete a directory", rmdirParams, deleteDirectory);
    
    // Get file info tool
    JsonDocument infoParams;
    infoParams["path"]["type"] = "string";
    infoParams["path"]["required"] = true;
    mcpServer.registerTool("file.info", "Get file information", infoParams, getFileInfo);
    
    // Get storage info tool
    JsonDocument storageParams;
    storageParams["storage"]["type"] = "string";
    storageParams["storage"]["enum"] = JsonArray();
    storageParams["storage"]["enum"].add("spiffs");
    storageParams["storage"]["enum"].add("sd");
    storageParams["storage"]["enum"].add("all");
    storageParams["storage"]["default"] = "all";
    mcpServer.registerTool("file.storage", "Get storage information", storageParams, getStorageInfo);
    
    // Format storage tool
    JsonDocument formatParams;
    formatParams["storage"]["type"] = "string";
    formatParams["storage"]["required"] = true;
    formatParams["storage"]["enum"] = JsonArray();
    formatParams["storage"]["enum"].add("spiffs");
    formatParams["confirm"]["type"] = "boolean";
    formatParams["confirm"]["required"] = true;
    mcpServer.registerTool("file.format", "Format storage", formatParams, formatStorage);
    
    // Copy file tool
    JsonDocument copyParams;
    copyParams["source"]["type"] = "string";
    copyParams["source"]["required"] = true;
    copyParams["destination"]["type"] = "string";
    copyParams["destination"]["required"] = true;
    copyParams["overwrite"]["type"] = "boolean";
    copyParams["overwrite"]["default"] = false;
    mcpServer.registerTool("file.copy", "Copy a file", copyParams, copyFile);
    
    // Move file tool
    JsonDocument moveParams;
    moveParams["source"]["type"] = "string";
    moveParams["source"]["required"] = true;
    moveParams["destination"]["type"] = "string";
    moveParams["destination"]["required"] = true;
    moveParams["overwrite"]["type"] = "boolean";
    moveParams["overwrite"]["default"] = false;
    mcpServer.registerTool("file.move", "Move a file", moveParams, moveFile);
    
    // Exists tool
    JsonDocument existsParams;
    existsParams["path"]["type"] = "string";
    existsParams["path"]["required"] = true;
    mcpServer.registerTool("file.exists", "Check if file or directory exists", existsParams, exists);
}

void FileTools::loop() {
    // Nothing to do in loop for file tools
}

JsonDocument FileTools::listFiles(const JsonDocument& params) {
    String path = params["path"] | "/";
    bool recursive = params["recursive"] | false;
    String storage = params["storage"] | "auto";
    
    JsonDocument result;
    JsonArray files = result.createNestedArray("files");
    
    if (storage == "auto" || storage == "spiffs") {
        if (spiffsInitialized) {
            listDirectory(SPIFFS, path, files, recursive);
        }
    }
    
    if (storage == "auto" || storage == "sd") {
        if (sdInitialized) {
            String sdPath = isSDPath(path) ? path : String(SD_MOUNT_POINT) + path;
            listDirectory(SD, sdPath, files, recursive);
        }
    }
    
    result["path"] = path;
    result["count"] = files.size();
    
    return result;
}

JsonDocument FileTools::readFile(const JsonDocument& params) {
    String path = params["path"];
    String encoding = params["encoding"] | "text";
    size_t maxSize = params["maxSize"] | 10240;
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    if (!fs.exists(absPath)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "File not found";
        return result;
    }
    
    File file = fs.open(absPath, "r");
    if (!file) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to open file";
        return result;
    }
    
    size_t fileSize = file.size();
    if (fileSize > maxSize) {
        file.close();
        JsonDocument result;
        result["success"] = false;
        result["error"] = "File too large";
        result["size"] = fileSize;
        result["maxSize"] = maxSize;
        return result;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["size"] = fileSize;
    result["path"] = path;
    
    if (encoding == "text") {
        String content = file.readString();
        result["content"] = content;
    } else if (encoding == "base64") {
        // Base64 encoding would require additional implementation
        result["content"] = "Base64 encoding not implemented";
    } else if (encoding == "hex") {
        String hexContent = "";
        while (file.available()) {
            uint8_t byte = file.read();
            if (byte < 16) hexContent += "0";
            hexContent += String(byte, HEX);
        }
        result["content"] = hexContent;
    }
    
    file.close();
    return result;
}

JsonDocument FileTools::writeFile(const JsonDocument& params) {
    String path = params["path"];
    String content = params["content"];
    String encoding = params["encoding"] | "text";
    bool createPath = params["createPath"] | false;
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    // Create directory if needed
    if (createPath) {
        String dir = absPath.substring(0, absPath.lastIndexOf('/'));
        if (!fs.exists(dir)) {
            fs.mkdir(dir);
        }
    }
    
    File file = fs.open(absPath, "w");
    if (!file) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to open file for writing";
        return result;
    }
    
    size_t written = 0;
    if (encoding == "text") {
        written = file.print(content);
    } else if (encoding == "hex") {
        // Convert hex string to bytes
        for (size_t i = 0; i < content.length(); i += 2) {
            String byteStr = content.substring(i, i + 2);
            uint8_t byte = (uint8_t)strtol(byteStr.c_str(), NULL, 16);
            written += file.write(byte);
        }
    }
    
    file.close();
    
    JsonDocument result;
    result["success"] = true;
    result["path"] = path;
    result["written"] = written;
    
    return result;
}

JsonDocument FileTools::appendFile(const JsonDocument& params) {
    String path = params["path"];
    String content = params["content"];
    String encoding = params["encoding"] | "text";
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    File file = fs.open(absPath, "a");
    if (!file) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to open file for appending";
        return result;
    }
    
    size_t written = 0;
    if (encoding == "text") {
        written = file.print(content);
    }
    
    file.close();
    
    JsonDocument result;
    result["success"] = true;
    result["path"] = path;
    result["appended"] = written;
    
    return result;
}

JsonDocument FileTools::deleteFile(const JsonDocument& params) {
    String path = params["path"];
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    bool success = fs.remove(absPath);
    
    JsonDocument result;
    result["success"] = success;
    result["path"] = path;
    if (!success) {
        result["error"] = "Failed to delete file";
    }
    
    return result;
}

JsonDocument FileTools::renameFile(const JsonDocument& params) {
    String oldPath = params["oldPath"];
    String newPath = params["newPath"];
    
    FS& fs = getFileSystem(oldPath);
    String absOldPath = getAbsolutePath(oldPath);
    String absNewPath = getAbsolutePath(newPath);
    
    bool success = fs.rename(absOldPath, absNewPath);
    
    JsonDocument result;
    result["success"] = success;
    result["oldPath"] = oldPath;
    result["newPath"] = newPath;
    if (!success) {
        result["error"] = "Failed to rename file";
    }
    
    return result;
}

JsonDocument FileTools::createDirectory(const JsonDocument& params) {
    String path = params["path"];
    bool recursive = params["recursive"] | false;
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    bool success = false;
    if (recursive) {
        // Create directories recursively
        String currentPath = "";
        int start = 0;
        int end = absPath.indexOf('/', start);
        
        while (end != -1) {
            currentPath += absPath.substring(start, end + 1);
            if (!fs.exists(currentPath)) {
                fs.mkdir(currentPath);
            }
            start = end + 1;
            end = absPath.indexOf('/', start);
        }
        
        if (start < absPath.length()) {
            currentPath += absPath.substring(start);
            if (!fs.exists(currentPath)) {
                success = fs.mkdir(currentPath);
            } else {
                success = true;
            }
        }
    } else {
        success = fs.mkdir(absPath);
    }
    
    JsonDocument result;
    result["success"] = success;
    result["path"] = path;
    if (!success) {
        result["error"] = "Failed to create directory";
    }
    
    return result;
}

JsonDocument FileTools::deleteDirectory(const JsonDocument& params) {
    String path = params["path"];
    bool recursive = params["recursive"] | false;
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    bool success = false;
    if (recursive) {
        // SPIFFS doesn't support rmdir, only remove
        // For SD card, we'd need to implement recursive deletion
        success = fs.rmdir(absPath);
    } else {
        success = fs.rmdir(absPath);
    }
    
    JsonDocument result;
    result["success"] = success;
    result["path"] = path;
    if (!success) {
        result["error"] = "Failed to delete directory";
    }
    
    return result;
}

JsonDocument FileTools::getFileInfo(const JsonDocument& params) {
    String path = params["path"];
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    if (!fs.exists(absPath)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "File not found";
        return result;
    }
    
    File file = fs.open(absPath, "r");
    if (!file) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to open file";
        return result;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["path"] = path;
    result["name"] = file.name();
    result["size"] = file.size();
    result["isDirectory"] = file.isDirectory();
    
    file.close();
    
    return result;
}

JsonDocument FileTools::getStorageInfo(const JsonDocument& params) {
    String storage = params["storage"] | "all";
    
    JsonDocument result;
    
    if (storage == "all" || storage == "spiffs") {
        if (spiffsInitialized) {
            StorageInfo info = getStorageStats(SPIFFS, "SPIFFS");
            JsonObject spiffsInfo = result.createNestedObject("spiffs");
            spiffsInfo["total"] = info.totalBytes;
            spiffsInfo["used"] = info.usedBytes;
            spiffsInfo["free"] = info.freeBytes;
            spiffsInfo["percentUsed"] = info.percentUsed;
            spiffsInfo["mounted"] = info.mounted;
        }
    }
    
    if (storage == "all" || storage == "sd") {
        if (sdInitialized) {
            StorageInfo info = getStorageStats(SD, "SD");
            JsonObject sdInfo = result.createNestedObject("sd");
            sdInfo["total"] = info.totalBytes;
            sdInfo["used"] = info.usedBytes;
            sdInfo["free"] = info.freeBytes;
            sdInfo["percentUsed"] = info.percentUsed;
            sdInfo["mounted"] = info.mounted;
            sdInfo["type"] = SD.cardType() == CARD_MMC ? "MMC" : 
                            SD.cardType() == CARD_SD ? "SDSC" :
                            SD.cardType() == CARD_SDHC ? "SDHC" : "Unknown";
        }
    }
    
    return result;
}

JsonDocument FileTools::formatStorage(const JsonDocument& params) {
    String storage = params["storage"];
    bool confirm = params["confirm"] | false;
    
    if (!confirm) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Must confirm format operation";
        return result;
    }
    
    bool success = false;
    if (storage == "spiffs") {
        SPIFFS.end();
        success = SPIFFS.format();
        if (success) {
            spiffsInitialized = initSPIFFS();
        }
    }
    
    JsonDocument result;
    result["success"] = success;
    result["storage"] = storage;
    if (!success) {
        result["error"] = "Format operation failed";
    }
    
    return result;
}

JsonDocument FileTools::copyFile(const JsonDocument& params) {
    String source = params["source"];
    String destination = params["destination"];
    bool overwrite = params["overwrite"] | false;
    
    FS& srcFS = getFileSystem(source);
    FS& dstFS = getFileSystem(destination);
    String srcPath = getAbsolutePath(source);
    String dstPath = getAbsolutePath(destination);
    
    if (!srcFS.exists(srcPath)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Source file not found";
        return result;
    }
    
    if (!overwrite && dstFS.exists(dstPath)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Destination file already exists";
        return result;
    }
    
    File srcFile = srcFS.open(srcPath, "r");
    if (!srcFile) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to open source file";
        return result;
    }
    
    File dstFile = dstFS.open(dstPath, "w");
    if (!dstFile) {
        srcFile.close();
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to create destination file";
        return result;
    }
    
    bool success = copyFileContent(srcFile, dstFile);
    size_t size = srcFile.size();
    
    srcFile.close();
    dstFile.close();
    
    JsonDocument result;
    result["success"] = success;
    result["source"] = source;
    result["destination"] = destination;
    result["size"] = size;
    
    return result;
}

JsonDocument FileTools::moveFile(const JsonDocument& params) {
    String source = params["source"];
    String destination = params["destination"];
    bool overwrite = params["overwrite"] | false;
    
    // Try rename first (if same filesystem)
    if (!isSDPath(source) && !isSDPath(destination)) {
        // Both SPIFFS
        JsonDocument renameResult = renameFile(params);
        if (renameResult["success"]) {
            return renameResult;
        }
    }
    
    // Otherwise copy and delete
    JsonDocument copyResult = copyFile(params);
    if (copyResult["success"]) {
        JsonDocument deleteParams;
        deleteParams["path"] = source;
        deleteFile(deleteParams);
    }
    
    return copyResult;
}

JsonDocument FileTools::exists(const JsonDocument& params) {
    String path = params["path"];
    
    FS& fs = getFileSystem(path);
    String absPath = getAbsolutePath(path);
    
    bool exists = fs.exists(absPath);
    
    JsonDocument result;
    result["exists"] = exists;
    result["path"] = path;
    
    if (exists) {
        File file = fs.open(absPath, "r");
        if (file) {
            result["isDirectory"] = file.isDirectory();
            result["size"] = file.size();
            file.close();
        }
    }
    
    return result;
}

FS& FileTools::getFileSystem(const String& path) {
    if (isSDPath(path)) {
        return SD;
    }
    return SPIFFS;
}

String FileTools::getAbsolutePath(const String& path) {
    if (path.startsWith(SD_MOUNT_POINT)) {
        return path;
    }
    if (path.startsWith("/sd/")) {
        return path;
    }
    if (path.startsWith(SPIFFS_MOUNT_POINT)) {
        return path;
    }
    return path;
}

bool FileTools::isSDPath(const String& path) {
    return path.startsWith(SD_MOUNT_POINT) || path.startsWith("/sd/");
}

StorageInfo FileTools::getStorageStats(FS& fs, const String& type) {
    StorageInfo info;
    info.type = type;
    
    if (type == "SPIFFS") {
        info.totalBytes = SPIFFS.totalBytes();
        info.usedBytes = SPIFFS.usedBytes();
        info.freeBytes = info.totalBytes - info.usedBytes;
        info.percentUsed = (info.usedBytes * 100) / info.totalBytes;
        info.mounted = spiffsInitialized;
    } else if (type == "SD") {
        info.totalBytes = SD.totalBytes();
        info.usedBytes = SD.usedBytes();
        info.freeBytes = info.totalBytes - info.usedBytes;
        info.percentUsed = (info.usedBytes * 100) / info.totalBytes;
        info.mounted = sdInitialized;
    }
    
    return info;
}

void FileTools::listDirectory(FS& fs, const String& dirname, JsonArray& files, bool recursive) {
    File root = fs.open(dirname);
    if (!root || !root.isDirectory()) {
        return;
    }
    
    File file = root.openNextFile();
    while (file) {
        JsonObject fileObj = files.createNestedObject();
        fileObj["name"] = String(file.name());
        fileObj["size"] = file.size();
        fileObj["isDirectory"] = file.isDirectory();
        
        if (file.isDirectory() && recursive) {
            JsonArray subFiles = fileObj.createNestedArray("files");
            listDirectory(fs, file.name(), subFiles, recursive);
        }
        
        file = root.openNextFile();
    }
}

bool FileTools::copyFileContent(File& src, File& dst) {
    const size_t bufferSize = 512;
    uint8_t buffer[bufferSize];
    
    while (src.available()) {
        size_t bytesRead = src.read(buffer, bufferSize);
        size_t bytesWritten = dst.write(buffer, bytesRead);
        if (bytesWritten != bytesRead) {
            return false;
        }
    }
    
    return true;
}

String FileTools::getMimeType(const String& filename) {
    if (filename.endsWith(".html")) return "text/html";
    if (filename.endsWith(".css")) return "text/css";
    if (filename.endsWith(".js")) return "application/javascript";
    if (filename.endsWith(".json")) return "application/json";
    if (filename.endsWith(".png")) return "image/png";
    if (filename.endsWith(".jpg") || filename.endsWith(".jpeg")) return "image/jpeg";
    if (filename.endsWith(".gif")) return "image/gif";
    if (filename.endsWith(".ico")) return "image/x-icon";
    if (filename.endsWith(".txt")) return "text/plain";
    if (filename.endsWith(".pdf")) return "application/pdf";
    if (filename.endsWith(".zip")) return "application/zip";
    return "application/octet-stream";
}

bool FileTools::initSPIFFS() {
    if (!SPIFFS.begin(true)) {
        Serial.println("SPIFFS mount failed");
        return false;
    }
    
    spiffsInitialized = true;
    Serial.println("SPIFFS mounted successfully");
    Serial.printf("Total: %u bytes, Used: %u bytes\n", 
                  SPIFFS.totalBytes(), SPIFFS.usedBytes());
    return true;
}

bool FileTools::initSD() {
    if (!SD.begin(SD_CS)) {
        Serial.println("SD card mount failed");
        return false;
    }
    
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("No SD card attached");
        SD.end();
        return false;
    }
    
    sdInitialized = true;
    Serial.print("SD Card Type: ");
    if (cardType == CARD_MMC) {
        Serial.println("MMC");
    } else if (cardType == CARD_SD) {
        Serial.println("SDSC");
    } else if (cardType == CARD_SDHC) {
        Serial.println("SDHC");
    } else {
        Serial.println("UNKNOWN");
    }
    
    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    Serial.printf("SD Card Size: %lluMB\n", cardSize);
    
    return true;
}