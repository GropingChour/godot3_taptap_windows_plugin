tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

# Token 加密工具
# 从配置文件读取 Client Token 和密钥，生成加密 Token

func _run():
	print_separator()
	print("🔐 TapTap Token 加密工具")
	print_separator()
	print("")
	
	# 加载配置
	var client_token = get_client_token()
	var encryption_key = get_encryption_key()
	
	# 验证输入
	if client_token.empty():
		printerr("❌ 错误：Client Token 未配置")
		printerr("   请编辑配置文件：addons/godot3_taptap/editor/taptap_config.json")
		printerr("   设置 'client_token' 字段")
		print("")
		print_separator()
		return
	
	if not validate_token(client_token):
		printerr("⚠️  警告：Client Token 格式可能不正确（长度: ", client_token.length(), "）")
	
	if not validate_key(encryption_key):
		printerr("⚠️  警告：加密密钥格式不正确")
	
	print("📋 配置信息：")
	print("  Client Token: ", client_token.substr(0, 20), "... (长度: ", client_token.length(), ")")
	print("  加密密钥: ", encryption_key)
	print("")
	
	# 执行加密
	print("🔒 正在加密...")
	var encrypted = encrypt_token(client_token, encryption_key)
	
	if encrypted.empty():
		printerr("❌ 加密失败")
		print_separator()
		return
	
	print("✅ 加密成功！")
	print("")
	print("加密后的 Token：")
	print("")
	print("  ", encrypted)
	print("")
	
	# 验证解密
	print("🔍 验证解密...")
	var decrypted = decrypt_token(encrypted, encryption_key)
	
	if decrypted == client_token:
		print("✅ 验证成功！加密/解密正常工作")
	else:
		printerr("❌ 验证失败！解密结果不匹配")
		printerr("   原始: ", client_token.substr(0, 20), "...")
		printerr("   解密: ", decrypted.substr(0, 20), "...")
	
	print("")
	print("📝 使用方法：")
	print("在 GDScript 中使用加密 Token 初始化 SDK：")
	print("")
	print('  const ENCRYPTED_TOKEN = "', encrypted, '"')
	print('  TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)')
	print("")
	print_separator()

# 提供独立方法供 GUI 调用
func encrypt_from_config() -> Dictionary:
	"""从配置加密，返回结果字典（供 GUI 调用）"""
	var result = {
		"success": false,
		"encrypted_token": "",
		"error": ""
	}
	
	var client_token = get_client_token()
	var encryption_key = get_encryption_key()
	
	if client_token.empty():
		result["error"] = "Client Token 未配置"
		return result
	
	var encrypted = encrypt_token(client_token, encryption_key)
	if encrypted.empty():
		result["error"] = "加密失败"
		return result
	
	# 验证解密
	var decrypted = decrypt_token(encrypted, encryption_key)
	if decrypted != client_token:
		result["error"] = "加密验证失败"
		return result
	
	result["success"] = true
	result["encrypted_token"] = encrypted
	return result

func encrypt_custom(plain_token: String, key: String) -> Dictionary:
	"""使用自定义 Token 和密钥加密（供 GUI 调用）"""
	var result = {
		"success": false,
		"encrypted_token": "",
		"error": ""
	}
	
	if plain_token.empty():
		result["error"] = "Token 为空"
		return result
	
	if key.empty():
		result["error"] = "密钥为空"
		return result
	
	var encrypted = encrypt_token(plain_token, key)
	if encrypted.empty():
		result["error"] = "加密失败"
		return result
	
	# 验证解密
	var decrypted = decrypt_token(encrypted, key)
	if decrypted != plain_token:
		result["error"] = "加密验证失败"
		return result
	
	result["success"] = true
	result["encrypted_token"] = encrypted
	return result
