tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

# iOS 平台密钥生成工具
# 将密钥写入 iOS 插件的 .gdip 配置文件

const GDIP_PATH = "res://ios/plugins/godot3_taptap/godot3_taptap.gdip"

func get_platform_key_path() -> String:
	return GDIP_PATH

func save_key_to_platform_file(key: String) -> bool:
	"""保存密钥到 iOS .gdip 文件"""
	var gdip_path = ProjectSettings.globalize_path(GDIP_PATH)
	
	# 确保目录存在
	var dir = Directory.new()
	var dir_path = gdip_path.get_base_dir()
	if not dir.dir_exists(dir_path):
		if dir.make_dir_recursive(dir_path) != OK:
			printerr("无法创建目录: ", dir_path)
			return false
	
	var config = ConfigFile.new()
	
	# 如果文件存在，先加载
	var file = File.new()
	if file.file_exists(gdip_path):
		var err = config.load(gdip_path)
		if err != OK:
			printerr("无法加载 .gdip 文件: ", err)
			return false
	
	# 更新或添加密钥到 [plist] 部分
	config.set_value("plist", "TapTapDecryptKey:string_input", key)
	
	# 保存回文件
	var err = config.save(gdip_path)
	if err == OK:
		return true
	else:
		printerr("无法保存 .gdip 文件: ", err)
		return false

func _run():
	print_separator()
	print("🔑 TapTap iOS 密钥生成工具")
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
	print("💾 正在保存密钥到 iOS .gdip 文件...")
	var success = save_key_to_platform_file(key)
	
	if success:
		print("✅ 成功！")
		print("   .gdip 文件: ", ProjectSettings.globalize_path(GDIP_PATH))
		print("   密钥值: ", key)
		print("   配置位置: [plist] → TapTapDecryptKey:string_input")
	else:
		printerr("❌ 保存失败")
		printerr("   请检查文件权限或手动编辑 .gdip 文件")
		printerr("   在 [plist] 部分添加:")
		printerr('   TapTapDecryptKey:string_input="', key, '"')
	
	print("")
	print("🔒 安全提醒：")
	print("• 密钥已保存在 .gdip 文件的 [plist] 部分")
	print("• 团队成员可以各自修改 .gdip 使用不同密钥")
	print("• 或在导出时在 iOS → Options → Plugins → TapTapLogin 中输入")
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
		result["file_path"] = ProjectSettings.globalize_path(GDIP_PATH)
	else:
		result["error"] = "保存文件失败"
	
	return result
