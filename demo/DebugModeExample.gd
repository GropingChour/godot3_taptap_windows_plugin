extends Node

# 调试模式和ZIP文件保留功能示例
# Debug Mode and ZIP File Retention Example

func _ready():
    # 在开发环境中启用ZIP文件保留
    # Enable ZIP retention in development environment
    if OS.is_debug_build():
        TapTap.setKeepTempZipFiles(true)
        print("[Debug] ZIP file retention enabled")
    
    # 连接云存档信号
    # Connect cloud save signals
    TapTap.connect("onCreateArchiveSuccess", self, "_on_create_success")
    TapTap.connect("onCreateArchiveFailed", self, "_on_create_failed")
    
    # 创建云存档
    # Create cloud archive
    var metadata = {
        "level": 5,
        "score": 1000,
        "timestamp": OS.get_unix_time()
    }
    
    TapTap.createArchive(metadata, "user://saves/game1", "")

func _on_create_success(json_str):
    print("[Success] Archive created: ", json_str)
    
    # 在调试模式下检查保留的ZIP文件
    # In debug mode, check retained ZIP files
    if TapTap.isKeepTempZipFiles():
        print("[Debug] Check retained ZIP at: ", OS.get_user_data_dir(), "/temp/")
        print("[Debug] You can inspect the ZIP file with a hex editor or ZIP tool")
        
        # 可选：在检查完后清理
        # Optional: Clean up after inspection
        # clean_debug_zips()
        # TapTap.setKeepTempZipFiles(false)

func _on_create_failed(json_str):
    print("[Error] Archive creation failed: ", json_str)
    
    # 失败时也可以检查ZIP文件（如果已生成）
    # Can also check ZIP file on failure (if it was generated)
    if TapTap.isKeepTempZipFiles():
        print("[Debug] Check retained ZIP for debugging")

# 清理调试用的ZIP文件
# Clean up debug ZIP files
func clean_debug_zips():
    var dir = Directory.new()
    var paths_to_check = ["user://temp", "user://downloads"]
    
    for path in paths_to_check:
        if dir.open(path) == OK:
            dir.list_dir_begin(true, true)
            var file_name = dir.get_next()
            while file_name != "":
                if file_name.ends_with(".cloudsave.zip"):
                    var full_path = path + "/" + file_name
                    print("[Cleanup] Deleting: ", full_path)
                    dir.remove(file_name)
                file_name = dir.get_next()
            dir.list_dir_end()

# 在退出前禁用ZIP保留
# Disable ZIP retention before exit
func _exit_tree():
    TapTap.setKeepTempZipFiles(false)
    print("[Cleanup] ZIP retention disabled")
    
    # 可选：清理所有调试文件
    # Optional: Clean up all debug files
    # clean_debug_zips()

# ======================================
# 生产环境配置示例
# Production Environment Example
# ======================================

func _ready_production():
    # 生产环境中始终禁用ZIP保留
    # Always disable ZIP retention in production
    TapTap.setKeepTempZipFiles(false)
    
    # 其他生产环境配置...
    # Other production configurations...

# ======================================
# 日志级别配置示例
# Log Level Configuration Example
# ======================================

# 注意：详细日志（verbose logs）是编译期控制的
# Note: Verbose logs are compile-time controlled
#
# Debug build (scons target=debug):
#   - 包含所有详细日志 (includes all verbose logs)
#   - [VERBOSE] 前缀的日志会出现 ([VERBOSE] prefixed logs appear)
#
# Release build (scons target=release):
#   - 详细日志完全移除 (verbose logs completely removed)
#   - 零性能影响 (zero performance impact)

# ======================================
# 调试工作流示例
# Debug Workflow Example
# ======================================

var debug_session_active = false

func start_debug_session():
    if not OS.is_debug_build():
        print("[Warning] Not in debug build, verbose logs won't appear")
        return
    
    debug_session_active = true
    TapTap.setKeepTempZipFiles(true)
    
    print("=== Debug Session Started ===")
    print("Verbose logs: ENABLED (compile-time)")
    print("ZIP retention: ENABLED (runtime)")
    print("Temp files location: ", OS.get_user_data_dir())
    print("============================")

func end_debug_session():
    if not debug_session_active:
        return
    
    print("=== Ending Debug Session ===")
    
    # 显示保留的文件
    # Show retained files
    list_retained_zips()
    
    # 询问是否清理
    # Ask if cleanup is needed
    # (在实际应用中可以用对话框)
    # (In actual app, you can use a dialog)
    print("Clean up debug files? Call clean_debug_zips() if needed")
    
    debug_session_active = false

func list_retained_zips():
    var dir = Directory.new()
    var paths = ["user://temp", "user://downloads"]
    
    print("=== Retained ZIP Files ===")
    for path in paths:
        if dir.open(path) == OK:
            dir.list_dir_begin(true, true)
            var file_name = dir.get_next()
            while file_name != "":
                if file_name.ends_with(".cloudsave.zip"):
                    var file = File.new()
                    var full_path = path + "/" + file_name
                    if file.file_exists(full_path):
                        file.open(full_path, File::READ)
                        var size = file.get_len()
                        file.close()
                        print("  - ", full_path, " (", size, " bytes)")
                file_name = dir.get_next()
            dir.list_dir_end()
    print("========================")

# ======================================
# 自动化测试示例
# Automated Testing Example
# ======================================

func test_cloud_save_with_retention():
    # 启用保留以便测试后检查
    # Enable retention for post-test inspection
    TapTap.setKeepTempZipFiles(true)
    
    # 执行测试
    # Execute test
    var test_metadata = {"test": true, "run": 1}
    TapTap.createArchive(test_metadata, "user://test_saves", "")
    
    # 等待回调
    # Wait for callback
    yield(self, "test_complete")
    
    # 验证ZIP文件存在
    # Verify ZIP file exists
    var dir = Directory.new()
    var found = false
    
    if dir.open("user://temp") == OK:
        dir.list_dir_begin(true, true)
        var file_name = dir.get_next()
        while file_name != "":
            if file_name.ends_with(".cloudsave.zip"):
                found = true
                print("[Test] Found retained ZIP: ", file_name)
                
                # 可以进一步验证ZIP内容
                # Can further verify ZIP contents
                verify_zip_contents("user://temp/" + file_name)
                break
            file_name = dir.get_next()
        dir.list_dir_end()
    
    assert(found, "Expected retained ZIP file not found")
    
    # 测试完成后清理
    # Clean up after test
    clean_debug_zips()
    TapTap.setKeepTempZipFiles(false)

func verify_zip_contents(zip_path):
    # 这里可以添加ZIP内容验证逻辑
    # Add ZIP content verification logic here
    # 例如：检查文件名是否正确编码
    # Example: Check if filenames are correctly encoded
    
    var file = File.new()
    if file.file_exists(zip_path):
        print("[Test] ZIP file exists: ", zip_path)
        print("[Test] Size: ", file.get_len(), " bytes")
        
        # 可以使用 ZipArchiver 解压并验证
        # Can use ZipArchiver to extract and verify
        # TapTap.unzipFromBytes(...) to extract and check files
    else:
        print("[Test] ERROR: ZIP file not found")
