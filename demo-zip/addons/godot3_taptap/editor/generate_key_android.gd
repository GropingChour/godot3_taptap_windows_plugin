tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

# Android 平台密钥生成工具
# 将密钥写入 Android 平台的资源文件

const RAW_PATH = "res://android/build/Godot3TapTap/src/main/res/raw/taptap_decrypt_key.txt"
const XML_PATH = "res://android/build/Godot3TapTap/src/main/res/values/taptap_keys.xml"

func get_platform_key_path() -> String:
	return RAW_PATH

func save_key_to_platform_file(key: String) -> bool:
	"""保存密钥到 Android 平台文件（RAW 和 XML）"""
	var raw_success = _save_key_to_raw(key)
	var xml_success = _save_key_to_xml(key)
	return raw_success or xml_success

func _save_key_to_raw(key: String) -> bool:
	"""保存密钥到 RAW 文件"""
	var file = File.new()
	var raw_path = ProjectSettings.globalize_path(RAW_PATH)
	
	# 确保目录存在
	var dir = Directory.new()
	var dir_path = raw_path.get_base_dir()
	if not dir.dir_exists(dir_path):
		if dir.make_dir_recursive(dir_path) != OK:
			printerr("无法创建目录: ", dir_path)
			return false
	
	if file.open(raw_path, File.WRITE) == OK:
		file.store_string("# TapTap Android 平台加密密钥\n")
		file.store_string("# 请妥善保管此密钥，不要提交到版本控制系统\n")
		file.store_string("# 此文件由 generate_key_android.gd 自动生成\n")
		file.store_string(key)
		file.close()
		return true
	else:
		printerr("无法写入 RAW 文件: ", raw_path)
		return false

func _save_key_to_xml(key: String) -> bool:
	"""保存密钥到 XML 文件"""
	var file = File.new()
	var xml_path = ProjectSettings.globalize_path(XML_PATH)
	
	# 确保目录存在
	var dir = Directory.new()
	var dir_path = xml_path.get_base_dir()
	if not dir.dir_exists(dir_path):
		if dir.make_dir_recursive(dir_path) != OK:
			printerr("无法创建目录: ", dir_path)
			return false
	
	if file.open(xml_path, File.WRITE) == OK:
		var xml_content = """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <!-- TapTap 加密密钥 -->
    <!-- 请妥善保管此密钥，不要提交到版本控制系统 -->
    <!-- 此文件由 generate_key_android.gd 自动生成 -->
    <string name="taptap_decrypt_key">""" + key + """</string>
</resources>"""
		file.store_string(xml_content)
		file.close()
		return true
	else:
		printerr("无法写入 XML 文件: ", xml_path)
		return false

func _run():
	print_separator()
	print("🔑 TapTap Android 密钥生成工具")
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
	print("💾 正在保存密钥到 Android 资源文件...")
	var raw_success = _save_key_to_raw(key)
	var xml_success = _save_key_to_xml(key)
	
	if raw_success or xml_success:
		print("✅ 成功！")
		if raw_success:
			print("   RAW 文件: ", ProjectSettings.globalize_path(RAW_PATH))
		if xml_success:
			print("   XML 文件: ", ProjectSettings.globalize_path(XML_PATH))
		print("   密钥值: ", key)
	else:
		printerr("❌ 保存失败")
		printerr("   请检查文件权限或手动创建文件")
	
	print("")
	print("🔒 安全提醒：")
	print("• 不要将密钥文件提交到公开的版本控制系统")
	print("• 建议在 .gitignore 中添加:")
	print("  - android/build/Godot3TapTap/src/main/res/raw/taptap_decrypt_key.txt")
	print("  - android/build/Godot3TapTap/src/main/res/values/taptap_keys.xml")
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
		"file_paths": [],
		"error": ""
	}
	
	var key = get_encryption_key()
	
	if not validate_key(key):
		result["error"] = "密钥格式不正确"
		return result
	
	var raw_success = _save_key_to_raw(key)
	var xml_success = _save_key_to_xml(key)
	
	if raw_success or xml_success:
		result["success"] = true
		result["key"] = key
		if raw_success:
			result["file_paths"].append(ProjectSettings.globalize_path(RAW_PATH))
		if xml_success:
			result["file_paths"].append(ProjectSettings.globalize_path(XML_PATH))
	else:
		result["error"] = "保存文件失败"
	
	return result
