#include "ZipArchiver.h"
#include <Godot.hpp>
#include <Directory.hpp>
#include <File.hpp>
#include <ProjectSettings.hpp>
#include "miniz.h"
#include <cstdio>
#include <cstring>

using namespace godot;

void ZipArchiver::_register_methods() {
    register_method("zipDirectory", &ZipArchiver::zipDirectory);
    register_method("unzipFromBytes", &ZipArchiver::unzipFromBytes);
    register_method("setDebugEnabled", &ZipArchiver::setDebugEnabled);
    register_method("isDebugEnabled", &ZipArchiver::isDebugEnabled);
}

ZipArchiver::ZipArchiver() : debug_enabled(false) {
}

ZipArchiver::~ZipArchiver() {
}

void ZipArchiver::_init() {
    debug_enabled = false;
}

// ==================== 公共 API 实现 ====================

void ZipArchiver::setDebugEnabled(bool enabled) {
    debug_enabled = enabled;
    if (enabled) {
        Godot::print("[ZipArchiver] Debug logging enabled");
    }
}

bool ZipArchiver::isDebugEnabled() const {
    return debug_enabled;
}

bool ZipArchiver::zipDirectory(String sourceDirPath, String zipFilePath) {
    printDebugC("==================== Starting ZIP compression ====================");
    
    // 立即转换为C字符串，避免String缓存破坏
    char sourceBuffer[1024];
    char zipBuffer[1024];
    safeCopyString(sourceBuffer, sizeof(sourceBuffer), sourceDirPath.utf8().get_data());
    safeCopyString(zipBuffer, sizeof(zipBuffer), zipFilePath.utf8().get_data());
    
    // 调试：打印原始传入参数
    if (debug_enabled) {
        char debugMsg[2048];
        sprintf_s(debugMsg, sizeof(debugMsg), "[DEBUG] sourceDirPath: '%s'", sourceBuffer);
        printDebugVerboseC(debugMsg);
        sprintf_s(debugMsg, sizeof(debugMsg), "[DEBUG] zipFilePath: '%s'", zipBuffer);
        printDebugVerboseC(debugMsg);
    }
    
    // 转换为全局路径
    String tempSource(sourceBuffer);
    String tempZip(zipBuffer);
    String globalSourceStr = toGlobalPath(tempSource);
    String globalZipStr = toGlobalPath(tempZip);
    
    char globalSourcePath[1024];
    char globalZipPath[1024];
    safeCopyString(globalSourcePath, sizeof(globalSourcePath), globalSourceStr.utf8().get_data());
    safeCopyString(globalZipPath, sizeof(globalZipPath), globalZipStr.utf8().get_data());
    
    if (debug_enabled) {
        char debugMsg[2048];
        sprintf_s(debugMsg, sizeof(debugMsg), "Source directory: %s", globalSourcePath);
        printDebugVerboseC(debugMsg);
        sprintf_s(debugMsg, sizeof(debugMsg), "Target ZIP file: %s", globalZipPath);
        printDebugVerboseC(debugMsg);
    }
    
    Directory *dir = Directory::_new();
    if (!dir) {
        Godot::print_error("Failed to create Directory object", "zipDirectory", __FILE__, __LINE__);
        return false;
    }
    
    // 检查源目录是否存在
    String checkSource(globalSourcePath);
    if (!dir->dir_exists(checkSource)) {
        Godot::print_error(String("Source directory does not exist: ") + String(globalSourcePath), 
                          "zipDirectory", __FILE__, __LINE__);
        dir->free();
        return false;
    }
    
    // 确保目标目录存在
    String tempZipPath(globalZipPath);
    String targetDir = tempZipPath.get_base_dir();
    if (!targetDir.empty() && !dir->dir_exists(targetDir)) {
        printDebugC("Creating target directory");
        Error mkdirResult = dir->make_dir_recursive(targetDir);
        if (mkdirResult != Error::OK) {
            Godot::print_error("Failed to create target directory", "zipDirectory", __FILE__, __LINE__);
            dir->free();
            return false;
        }
    }
    
    // 初始化ZIP writer
    printDebugC("Initializing miniz ZIP writer...");
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    
    mz_bool initResult = mz_zip_writer_init_file(&zip, globalZipPath, 0);
    
    if (!initResult) {
        int mz_error = mz_zip_get_last_error(&zip);
        const char *error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
        char errorMsg[2048];
        sprintf_s(errorMsg, sizeof(errorMsg), "Failed to create ZIP file: %s, miniz error: %s", 
                 globalZipPath, error_str);
        Godot::print_error(String(errorMsg), "zipDirectory", __FILE__, __LINE__);
        dir->free();
        return false;
    }
    
    printDebugC("Starting recursive compression...");
    bool success = zipDirectoryRecursiveInternal(&zip, globalSourcePath, globalSourcePath);
    
    // 完成ZIP写入
    printDebugC("Finalizing ZIP archive...");
    if (!mz_zip_writer_finalize_archive(&zip)) {
        int mz_error = mz_zip_get_last_error(&zip);
        const char *error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
        char errorMsg[2048];
        sprintf_s(errorMsg, sizeof(errorMsg), "Failed to finalize ZIP archive, miniz error: %s", error_str);
        Godot::print_error(String(errorMsg), "zipDirectory", __FILE__, __LINE__);
        success = false;
    }
    
    mz_zip_writer_end(&zip);
    dir->free();
    
    if (success) {
        printDebugC("==================== ZIP compression COMPLETED ====================");
    } else {
        printDebugC("==================== ZIP compression FAILED ====================");
    }
    
    return success;
}

bool ZipArchiver::unzipFromBytes(const PoolByteArray &zipData, String destDirPath) {
    // 立即转换为C字符串，避免String缓存破坏
    char globalDestPathBuffer[1024];
    String tempDest = toGlobalPath(destDirPath);
    safeCopyString(globalDestPathBuffer, sizeof(globalDestPathBuffer), tempDest.utf8().get_data());
    
    Directory *dir = Directory::_new();
    File *file = File::_new();
    
    // 确保目标目录存在
    String globalDestPathCheck(globalDestPathBuffer);
    if (!dir->dir_exists(globalDestPathCheck)) {
        if (dir->make_dir_recursive(globalDestPathCheck) != Error::OK) {
            char errorMsg[2048];
            sprintf_s(errorMsg, sizeof(errorMsg), "Failed to create destination directory: %s", globalDestPathBuffer);
            printDebugC(errorMsg);
            dir->free();
            file->free();
            return false;
        }
    }
    
    // 初始化ZIP reader
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    
    if (!mz_zip_reader_init_mem(&zip, zipData.read().ptr(), zipData.size(), 0)) {
        printDebugC("Failed to initialize ZIP reader");
        dir->free();
        file->free();
        return false;
    }
    
    if (debug_enabled) {
        char debugMsg[2048];
        sprintf_s(debugMsg, sizeof(debugMsg), "Extracting ZIP to: %s", globalDestPathBuffer);
        printDebugVerboseC(debugMsg);
    }
    
    // 获取ZIP中的文件数量
    int fileCount = (int)mz_zip_reader_get_num_files(&zip);
    if (debug_enabled) {
        char debugMsg[2048];
        sprintf_s(debugMsg, sizeof(debugMsg), "ZIP contains %d files", fileCount);
        printDebugVerboseC(debugMsg);
    }
    
    bool success = true;
    
    for (int i = 0; i < fileCount; i++) {
        mz_zip_archive_file_stat fileStat;
        if (!mz_zip_reader_file_stat(&zip, i, &fileStat)) {
            char errorMsg[256];
            sprintf_s(errorMsg, sizeof(errorMsg), "Failed to get file stat for index: %d", i);
            printDebugC(errorMsg);
            success = false;
            break;
        }
        
        // 跳过目录条目
        if (fileStat.m_is_directory) {
            continue;
        }
        
        // 立即复制文件名到独立缓冲区
        char fileNameBuffer[512];
        safeCopyString(fileNameBuffer, sizeof(fileNameBuffer), fileStat.m_filename);
        
        // 处理目录创建 - 使用纯C字符串操作
        char parentDirBuffer[1536];
        const char* lastSlash = strrchr(fileNameBuffer, '/');
        if (lastSlash != nullptr) {
            size_t parentPathLen = lastSlash - fileNameBuffer;
            sprintf_s(parentDirBuffer, sizeof(parentDirBuffer), "%s/%.*s", 
                     globalDestPathBuffer, (int)parentPathLen, fileNameBuffer);
            
            // 只在需要时创建String
            String parentDirCheck(parentDirBuffer);
            if (!dir->dir_exists(parentDirCheck)) {
                if (dir->make_dir_recursive(parentDirCheck) != Error::OK) {
                    char errorMsg[2048];
                    sprintf_s(errorMsg, sizeof(errorMsg), "Failed to create directory: %s", parentDirBuffer);
                    Godot::print_error(String(errorMsg), "unzipFromBytes", __FILE__, __LINE__);
                    success = false;
                    break;
                }
            }
        }
        
        // 文件操作 - 使用C字符串构建路径
        char outputPathBuffer[1536];
        sprintf_s(outputPathBuffer, sizeof(outputPathBuffer), "%s/%s", 
                 globalDestPathBuffer, fileNameBuffer);
        String outputPathForExtract(outputPathBuffer);
        
        // 解压文件到内存
        size_t uncompSize;
        void *pData = mz_zip_reader_extract_to_heap(&zip, i, &uncompSize, 0);
        if (!pData) {
            Godot::print_error("Failed to extract file from ZIP", "unzipFromBytes", __FILE__, __LINE__);
            success = false;
            break;
        }
        
        // 写入文件
        file->open(outputPathForExtract, File::WRITE);
        if (!file->is_open()) {
            Godot::print_error("Failed to create output file", "unzipFromBytes", __FILE__, __LINE__);
            mz_free(pData);
            success = false;
            break;
        }
        
        PoolByteArray fileData;
        fileData.resize(uncompSize);
        {
            PoolByteArray::Write w = fileData.write();
            memcpy(w.ptr(), pData, uncompSize);
        }
        
        file->store_buffer(fileData);
        file->close();
        mz_free(pData);
    }
    
    mz_zip_reader_end(&zip);
    dir->free();
    file->free();
    
    return success;
}

// ==================== 内部辅助方法实现 ====================

bool ZipArchiver::zipDirectoryRecursiveInternal(void *zipArchive, const char *basePath, const char *currentPath) {
    if (!zipArchive || !basePath || !currentPath) {
        Godot::print_error("Invalid parameters", "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
        return false;
    }
    
    mz_zip_archive *zip = (mz_zip_archive *)zipArchive;
    Directory *dir = Directory::_new();
    File *file = File::_new();
    
    if (!dir || !file) {
        Godot::print_error("Failed to create Directory or File object", "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
        if (dir) dir->free();
        if (file) file->free();
        return false;
    }
    
    // 只在调用Godot API时创建String
    String currentPathStr(currentPath);
    Error openResult = dir->open(currentPathStr);
    if (openResult != Error::OK) {
        char errorMsg[2048];
        sprintf_s(errorMsg, sizeof(errorMsg), "Failed to open directory: %s", currentPath);
        Godot::print_error(String(errorMsg), "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
        dir->free();
        file->free();
        return false;
    }
    
    dir->list_dir_begin(true, true);
    String fileName = dir->get_next();
    
    while (fileName != "") {
        // 将fileName转换为C字符串进行处理
        char fileNameBuffer[512];
        safeCopyString(fileNameBuffer, sizeof(fileNameBuffer), fileName.utf8().get_data());
        
        // 跳过临时的 .cloudsave.zip 文件
        if (fileName.ends_with(".cloudsave.zip")) {
            if (debug_enabled) {
                char debugMsg[1024];
                sprintf_s(debugMsg, sizeof(debugMsg), "Skipping temporary .cloudsave.zip file: %s", fileNameBuffer);
                printDebugC(debugMsg);
            }
            fileName = dir->get_next();
            continue;
        }
        
        // 构建完整路径：currentPath + "/" + fileName
        char fullPathBuffer[1536];
        sprintf_s(fullPathBuffer, sizeof(fullPathBuffer), "%s/%s", currentPath, fileNameBuffer);
        
        // 计算相对路径
        size_t baseLen = strlen(basePath);
        size_t fullLen = strlen(fullPathBuffer);
        if (fullLen <= baseLen) {
            Godot::print_error("Invalid path calculation", "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
            dir->list_dir_end();
            dir->free();
            file->free();
            return false;
        }
        
        // relativePath = fullPath.substr(baseLen + 1)
        const char *relativePath = fullPathBuffer + baseLen + 1;
        
        if (dir->current_is_dir()) {
            // 递归处理子目录
            if (!zipDirectoryRecursiveInternal(zip, basePath, fullPathBuffer)) {
                dir->list_dir_end();
                dir->free();
                file->free();
                return false;
            }
        } else {
            // 处理文件
            String fullPathStr(fullPathBuffer);
            Error fileOpenResult = file->open(fullPathStr, File::READ);
            if (fileOpenResult != Error::OK) {
                char errorMsg[2048];
                sprintf_s(errorMsg, sizeof(errorMsg), "Failed to open file: %s", fullPathBuffer);
                Godot::print_error(String(errorMsg), "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
                dir->list_dir_end();
                dir->free();
                file->free();
                return false;
            }
            
            if (file->is_open()) {
                int64_t fileLen = file->get_len();
                
                if (debug_enabled) {
                    printDebugVerboseC("========== FILE COMPRESSION START ==========");
                    char debugMsg[2048];
                    sprintf_s(debugMsg, sizeof(debugMsg), "File: %s (%lld bytes)", relativePath, fileLen);
                    printDebugVerboseC(debugMsg);
                }
                
                if (fileLen < 0 || fileLen > 500 * 1024 * 1024) { // 500MB limit
                    char errorMsg[512];
                    sprintf_s(errorMsg, sizeof(errorMsg), "Invalid or too large file size: %lld", fileLen);
                    Godot::print_error(String(errorMsg), "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
                    file->close();
                    fileName = dir->get_next();
                    continue;
                }
                
                PoolByteArray fileData = file->get_buffer(fileLen);
                file->close();
                
                // 添加文件到ZIP
                mz_bool addResult = mz_zip_writer_add_mem(zip, relativePath, fileData.read().ptr(), 
                                                         fileData.size(), MZ_DEFAULT_COMPRESSION);
                
                if (!addResult) {
                    int mz_error = mz_zip_get_last_error(zip);
                    const char *error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
                    char errorMsg[2048];
                    sprintf_s(errorMsg, sizeof(errorMsg), "Failed to add file to ZIP: %s, miniz error: %s", 
                             relativePath, error_str);
                    Godot::print_error(String(errorMsg), "zipDirectoryRecursiveInternal", __FILE__, __LINE__);
                    printDebugVerboseC("========== FILE COMPRESSION FAILED ==========");
                    dir->list_dir_end();
                    dir->free();
                    file->free();
                    return false;
                }
                
                if (debug_enabled) {
                    printDebugVerboseC("========== FILE COMPRESSION END (SUCCESS) ==========");
                }
            }
        }
        
        fileName = dir->get_next();
    }
    
    dir->list_dir_end();
    dir->free();
    file->free();
    
    return true;
}

bool ZipArchiver::deleteRecursiveInternal(const char *path) {
    Directory *dir = Directory::_new();
    File *file = File::_new();
    
    String pathStr(path);
    
    if (dir->dir_exists(pathStr)) {
        if (dir->open(pathStr) != Error::OK) {
            char errorMsg[2048];
            sprintf_s(errorMsg, sizeof(errorMsg), "Failed to open directory: %s", path);
            printDebugC(errorMsg);
            dir->free();
            file->free();
            return false;
        }
        
        dir->list_dir_begin(true, true);
        String fileName = dir->get_next();
        
        while (fileName != "") {
            char fileNameBuffer[512];
            safeCopyString(fileNameBuffer, sizeof(fileNameBuffer), fileName.utf8().get_data());
            
            char fullPathBuffer[1536];
            sprintf_s(fullPathBuffer, sizeof(fullPathBuffer), "%s/%s", path, fileNameBuffer);
            
            String fullPathStr(fullPathBuffer);
            if (dir->current_is_dir()) {
                if (!deleteRecursiveInternal(fullPathBuffer)) {
                    dir->free();
                    file->free();
                    return false;
                }
            } else {
                if (dir->remove(fullPathStr) != Error::OK) {
                    char errorMsg[2048];
                    sprintf_s(errorMsg, sizeof(errorMsg), "Failed to delete file: %s", fullPathBuffer);
                    printDebugC(errorMsg);
                    dir->free();
                    file->free();
                    return false;
                }
            }
            
            fileName = dir->get_next();
        }
        
        dir->list_dir_end();
        
        if (dir->remove(pathStr) != Error::OK) {
            char errorMsg[2048];
            sprintf_s(errorMsg, sizeof(errorMsg), "Failed to delete directory: %s", path);
            printDebugC(errorMsg);
            dir->free();
            file->free();
            return false;
        }
        
    } else if (file->file_exists(pathStr)) {
        Directory *parentDir = Directory::_new();
        if (parentDir->remove(pathStr) != Error::OK) {
            char errorMsg[2048];
            sprintf_s(errorMsg, sizeof(errorMsg), "Failed to delete file: %s", path);
            printDebugC(errorMsg);
            parentDir->free();
            dir->free();
            file->free();
            return false;
        }
        parentDir->free();
    }
    
    dir->free();
    file->free();
    return true;
}

void ZipArchiver::printDebug(const String &message) {
    if (debug_enabled) {
        // 每次构造新String，避免缓存破坏
        String prefix("[ZIP] ");
        Godot::print(prefix + message);
    }
}

void ZipArchiver::printDebugC(const char *message) {
    if (debug_enabled && message) {
        // 每次从C字符串构造新String
        char buffer[2048];
        sprintf_s(buffer, sizeof(buffer), "[ZIP] %s", message);
        Godot::print(String(buffer));
    }
}

void ZipArchiver::printDebugVerboseC(const char *message) {
#if defined(_DEBUG) || defined(DEBUG_ENABLED)
    if (debug_enabled && message) {
        // 详细日志只在DEBUG模式下输出
        char buffer[2048];
        sprintf_s(buffer, sizeof(buffer), "[ZIP-VERBOSE] %s", message);
        Godot::print(String(buffer));
    }
#endif
}

void ZipArchiver::safeCopyString(char *dest, size_t destSize, const char *src) {
    if (dest && src && destSize > 0) {
        strncpy_s(dest, destSize, src, _TRUNCATE);
        dest[destSize - 1] = '\0';  // 确保null终止
    }
}

String ZipArchiver::toGlobalPath(const String &godotPath) {
    if (godotPath.begins_with("user://") || godotPath.begins_with("res://")) {
        return ProjectSettings::get_singleton()->globalize_path(godotPath);
    }
    return godotPath;
}

void ZipArchiver::validateUtf8Encoding(const CharString &utf8Data, const String &originalString) {
    char debugBuffer[512];
    
    // 1. 打印原始字符串长度
    sprintf_s(debugBuffer, sizeof(debugBuffer), 
              "[ZIP]   Original String length (chars): %d", originalString.length());
    Godot::print(debugBuffer);
    
    // 2. 打印UTF-8字节长度
    sprintf_s(debugBuffer, sizeof(debugBuffer), 
              "[ZIP]   UTF-8 CharString length (bytes): %d", utf8Data.length());
    Godot::print(debugBuffer);
    
    // 3. 打印十六进制字节（每行16字节）
    Godot::print("[ZIP]   UTF-8 bytes (hex):");
    int bytesToPrint = (utf8Data.length() < 64) ? utf8Data.length() : 64;
    const char *data_ptr = utf8Data.get_data();
    for (int b = 0; b < bytesToPrint; b += 16) {
        char hexLine[256];
        char hexPart[128] = "";
        for (int i = 0; i < 16 && (b + i) < bytesToPrint; i++) {
            unsigned char byte = (unsigned char)data_ptr[b + i];
            char byteHex[8];
            sprintf_s(byteHex, sizeof(byteHex), "%02X ", byte);
            strcat_s(hexPart, sizeof(hexPart), byteHex);
        }
        sprintf_s(hexLine, sizeof(hexLine), "         %s", hexPart);
        Godot::print(hexLine);
    }
    
    // 4. 验证strlen vs length（只在Debug模式下进行深度验证）
    int actualBytes = strlen(data_ptr);
    sprintf_s(debugBuffer, sizeof(debugBuffer), 
              "[ZIP]   strlen: %d (should match UTF-8 length: %d)", 
              actualBytes, utf8Data.length());
    Godot::print(debugBuffer);
    
    if (actualBytes != utf8Data.length()) {
        sprintf_s(debugBuffer, sizeof(debugBuffer), 
                  "[ZIP] WARNING: strlen mismatch! Expected %d but got %d", 
                  utf8Data.length(), actualBytes);
        Godot::print(debugBuffer);
    }
}
