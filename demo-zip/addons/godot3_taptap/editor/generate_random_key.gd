tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

# 生成随机密钥工具
# 仅生成并打印密钥，不修改配置文件

func _run():
	print_separator()
	print("🎲 TapTap 随机密钥生成器")
	print_separator()
	print("")
	
	# 生成随机密钥
	var random_key = generate_random_key()
	
	print("生成的随机密钥：")
	print("")
	print("  ", random_key)
	print("")
	
	print("📝 使用方法：")
	print("1. 复制上面的密钥")
	print("2. 打开配置文件：addons/godot3_taptap/editor/taptap_config.json")
	print("3. 修改 'encryption_key' 字段为新密钥")
	print("4. 运行对应平台的密钥生成脚本写入密钥文件")
	print("")
	
	print("🔒 安全提醒：")
	print("• 妥善保管密钥，不要泄露")
	print("• 每个项目使用独立密钥")
	print("• 定期更换密钥以提高安全性")
	print("")
	print_separator()

# 提供独立方法供 GUI 调用
func generate_and_return_key() -> String:
	"""生成并返回随机密钥（供 GUI 调用）"""
	return generate_random_key()
