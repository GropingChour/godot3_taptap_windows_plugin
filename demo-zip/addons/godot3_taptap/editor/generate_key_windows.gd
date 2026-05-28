tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

# Windows 平台密钥生成工具
# 将密钥写入 Windows 平台的密钥文件

const KEY_FILE_PATH = "res://addons/godot3_taptap/bin/taptap_key_config.json"

func get_platform_key_path() -> String:
	return KEY_FILE_PATH

func save_key_to_platform_file(key: String) -> bool:
	"""保存密钥到 Windows 平台 JSON 配置文件"""
	var file = File.new()
	var file_path = ProjectSettings.globalize_path(KEY_FILE_PATH)
	
	# 确保目录存在
	var dir = Directory.new()
	var dir_path = file_path.get_base_dir()
	if not dir.dir_exists(dir_path):
		if dir.make_dir_recursive(dir_path) != OK:
			printerr("无法创建目录: ", dir_path)
			return false
	
	# 构建 JSON 配置
	var config = {
		"encryption_key": key,
		"_comment": "TapTap 加密密钥配置文件 - 请勿提交到版本控制系统",
		"_generated_by": "generate_key_windows.gd",
		"_platform": "Windows"
	}
	
	if file.open(file_path, File.WRITE) == OK:
		file.store_string(JSON.print(config, "\t"))
		file.close()
		return true
	else:
		printerr("无法写入密钥配置文件: ", file_path)
		return false

func _run():
	print_separator()
	print("🔑 TapTap Windows 密钥生成工具")
	print_separator()
	print("")
	
	# 获取配置中的密钥
	var key = get_encryption_key()
	
	if not validate_key(key):
		printerr("❌ 密钥格式不正确: ", key)
		printerr("   请先运行 generate_random_key.gd 生成新密钥")
		printerr("   或在配置文件中设置有效的密钥")
		print("")
		print_separator()
		return
	
	print("📋 配置密钥: ", key)
	print("")
	
	# 保存到文件
	print("💾 正在保存密钥到文件...")
	var success = save_key_to_platform_file(key)
	
	if success:
		print("✅ 成功！")
		print("   密钥文件: ", ProjectSettings.globalize_path(KEY_FILE_PATH))
		print("   密钥值: ", key)
	else:
		printerr("❌ 保存失败")
		printerr("   请检查文件权限或手动创建文件")
	
	print("")
	print("🔒 安全提醒：")
	print("• 不要将密钥文件提交到公开的版本控制系统")
	print("• 建议在 .gitignore 中添加:")
	print("  - addons/godot3_taptap/bin/taptap_key_config.json")
	print("")
	
	print("📝 下一步操作：")
	print("1. 运行 encrypt_token.gd 生成加密 Token")
	print("2. 在 GDScript 中使用 TapTap.initSdkWithEncryptedToken()")
	print("")
	print_separator()

# 提供独立方法供 GUI 调用
func generate_and_save_key_from_config() -> Dictionary:
	"""从配置读取密钥并保存到文件（供 GUI 调用）"""
	var result = {
		"success": false,
		"key": "",
		"file_path": "",
		"error": ""
	}
	
	var key = get_encryption_key()
	
	if not validate_key(key):
		result["error"] = "密钥格式不正确"
		return result
	
	if save_key_to_platform_file(key):
		result["success"] = true
		result["key"] = key
		result["file_path"] = ProjectSettings.globalize_path(KEY_FILE_PATH)
	else:
		result["error"] = "保存文件失败"
	
	return result

func generate_and_save_custom_key(key: String) -> Dictionary:
	"""使用自定义密钥保存到文件（供 GUI 调用）"""
	var result = {
		"success": false,
		"key": "",
		"file_path": "",
		"error": ""
	}
	
	if not validate_key(key):
		result["error"] = "密钥格式不正确"
		return result
	
	if save_key_to_platform_file(key):
		result["success"] = true
		result["key"] = key
		result["file_path"] = ProjectSettings.globalize_path(KEY_FILE_PATH)
	else:
		result["error"] = "保存文件失败"
	
	return result
