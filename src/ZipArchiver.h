#ifndef ZIPARCHIVER_H
#define ZIPARCHIVER_H

#include <Godot.hpp>
#include <Reference.hpp>
#include <String.hpp>
#include <PoolArrays.hpp>

namespace godot {

class ZipArchiver : public Reference {
    GODOT_CLASS(ZipArchiver, Reference)

public:
    static void _register_methods();
    
    ZipArchiver();
    ~ZipArchiver();
    
    void _init();
    
    // ==================== 公共 API ====================
    
    /**
     * 将目录压缩为ZIP文件
     * @param sourceDirPath 源目录路径（支持 user:// 和 res:// 路径）
     * @param zipFilePath 输出ZIP文件路径
     * @return 成功返回true，失败返回false
     */
    bool zipDirectory(String sourceDirPath, String zipFilePath);
    
    /**
     * 从字节数组解压ZIP到目录
     * @param zipData ZIP文件的字节数据
     * @param destDirPath 目标目录路径
     * @return 成功返回true，失败返回false
     */
    bool unzipFromBytes(const PoolByteArray &zipData, String destDirPath);
    
    /**
     * 启用或禁用调试日志输出
     * @param enabled true启用，false禁用
     */
    void setDebugEnabled(bool enabled);
    
    /**
     * 获取调试日志状态
     * @return 当前是否启用调试日志
     */
    bool isDebugEnabled() const;

private:
    bool debug_enabled;
    
    // ==================== 内部辅助方法（使用C字符串避免String缓存破坏） ====================
    
    /**
     * 递归压缩目录内容到ZIP - 内部使用C字符串
     * @param zipArchive miniz的zip_archive指针
     * @param basePath 基础路径（用于计算相对路径）
     * @param currentPath 当前正在处理的路径
     * @return 成功返回true，失败返回false
     */
    bool zipDirectoryRecursiveInternal(void *zipArchive, const char *basePath, const char *currentPath);
    
    /**
     * 递归删除文件或目录 - 内部使用C字符串
     * @param path 要删除的路径
     * @return 成功返回true，失败返回false
     */
    bool deleteRecursiveInternal(const char *path);
    
    /**
     * 打印调试信息（String版本，保留用于兼容性）
     * @param message String消息
     */
    void printDebug(const String &message);
    
    /**
     * 打印调试信息（每次构造新String避免缓存问题）
     * @param message C字符串消息
     */
    void printDebugC(const char *message);
    
    /**
     * 打印详细调试信息（仅在DEBUG模式下输出）
     * @param message C字符串消息
     */
    void printDebugVerboseC(const char *message);
    
    /**
     * 安全复制字符串到缓冲区
     */
    static void safeCopyString(char *dest, size_t destSize, const char *src);
    
    /**
     * 将Godot路径（user://、res://）转换为系统全局路径
     * @param godotPath Godot虚拟路径
     * @return 系统全局路径
     */
    String toGlobalPath(const String &godotPath);
    
    /**
     * 验证UTF-8字符串编码是否正确
     * @param utf8Data UTF-8编码的CharString
     * @param originalString 原始Godot String
     */
    void validateUtf8Encoding(const CharString &utf8Data, const String &originalString);
};

} // namespace godot

#endif // ZIPARCHIVER_H
