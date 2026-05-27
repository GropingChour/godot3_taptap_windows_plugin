tool
extends EditorScript

# TapTap 加密工具基类
# 提供加密/解密和密钥管理的通用功能

const CONFIG_PATH = "res://addons/godot3_taptap/editor/taptap_config.json"

# ==================== 配置管理 ====================

func load_config() -> Dictionary:
	"""加载配置文件"""
	var file = File.new()
	if not file.file_exists(CONFIG_PATH):
		printerr("配置文件不存在: ", CONFIG_PATH)
		return {}
	
	if file.open(CONFIG_PATH, File.READ) != OK:
		printerr("无法打开配置文件")
		return {}
	
	var content = file.get_as_text()
	file.close()
	
	var json = JSON.parse(content)
	if json.error != OK:
		printerr("配置文件 JSON 解析错误: ", json.error_string)
		return {}
	
	return json.result

func save_config(config: Dictionary) -> bool:
	"""保存配置文件"""
	var file = File.new()
	if file.open(CONFIG_PATH, File.WRITE) != OK:
		printerr("无法写入配置文件")
		return false
	
	file.store_string(JSON.print(config, "\t"))
	file.close()
	return true

func get_client_token() -> String:
	"""获取配置中的 Client Token"""
	var config = load_config()
	return config.get("client_token", "")

func get_encryption_key() -> String:
	"""获取配置中的加密密钥"""
	var config = load_config()
	return config.get("encryption_key", "TapTapz9mdoNZSItSxJOvG")

func set_client_token(token: String) -> bool:
	"""设置 Client Token"""
	var config = load_config()
	config["client_token"] = token
	return save_config(config)

func set_encryption_key(key: String) -> bool:
	"""设置加密密钥"""
	var config = load_config()
	config["encryption_key"] = key
	return save_config(config)

# ==================== 加密/解密 ====================

func encrypt_token(plain_text: String, key: String = "") -> String:
	"""XOR 加密并 Base64 编码"""
	if plain_text.empty():
		return ""
	
	if key.empty():
		key = get_encryption_key()
	
	if key.empty():
		printerr("加密密钥为空")
		return ""
	
	var plain_bytes = plain_text.to_utf8()
	var key_bytes = key.to_utf8()
	var encrypted_bytes = PoolByteArray()
	
	# XOR 加密
	for i in range(plain_bytes.size()):
		var plain_byte = plain_bytes[i]
		var key_byte = key_bytes[i % key_bytes.size()]
		var encrypted_byte = plain_byte ^ key_byte
		encrypted_bytes.append(encrypted_byte)
	
	# Base64 编码
	return Marshalls.raw_to_base64(encrypted_bytes)

func decrypt_token(encrypted_base64: String, key: String = "") -> String:
	"""Base64 解码并 XOR 解密"""
	if encrypted_base64.empty():
		return ""
	
	if key.empty():
		key = get_encryption_key()
	
	if key.empty():
		printerr("解密密钥为空")
		return ""
	
	# Base64 解码
	var encrypted_bytes = Marshalls.base64_to_raw(encrypted_base64)
	if encrypted_bytes.size() == 0:
		printerr("Base64 解码失败")
		return ""
	
	var key_bytes = key.to_utf8()
	var decrypted_bytes = PoolByteArray()
	
	# XOR 解密
	for i in range(encrypted_bytes.size()):
		var encrypted_byte = encrypted_bytes[i]
		var key_byte = key_bytes[i % key_bytes.size()]
		var decrypted_byte = encrypted_byte ^ key_byte
		decrypted_bytes.append(decrypted_byte)
	
	return decrypted_bytes.get_string_from_utf8()

# ==================== 密钥生成 ====================

func generate_random_key() -> String:
	"""生成 22 位随机密钥 (TapTap + 16位随机字符)"""
	var crypto = Crypto.new()
	var random_bytes = crypto.generate_random_bytes(16)
	var base64 = Marshalls.raw_to_base64(random_bytes)
	# 移除 Base64 中的特殊字符，只保留字母和数字
	var clean = base64.replace("=", "").replace("/", "").replace("+", "")
	return "TapTap" + clean.substr(0, 16)

# ==================== 密钥文件写入（子类实现）====================

func save_key_to_platform_file(key: String) -> bool:
	"""保存密钥到平台特定文件（子类必须实现）"""
	push_error("save_key_to_platform_file() must be implemented in subclass")
	return false

func get_platform_key_path() -> String:
	"""获取平台密钥文件路径（子类必须实现）"""
	push_error("get_platform_key_path() must be implemented in subclass")
	return ""

# ==================== 辅助方法 ====================

func validate_token(token: String) -> bool:
	"""验证 Token 格式"""
	if token.empty():
		return false
	# TapTap Token 通常是 40 位字母数字字符
	if token.length() < 20:
		return false
	return true

func validate_key(key: String) -> bool:
	"""验证密钥格式"""
	if key.empty():
		return false
	# 密钥应该是 TapTap + 16 位字符
	if not key.begins_with("TapTap"):
		return false
	if key.length() < 22:
		return false
	return true

func print_separator(_char: String = "=", count: int = 60):
	"""打印分隔线"""
	print(_char.repeat(count))

# ==================== EditorScript 入口（子类实现）====================

func _run():
	"""EditorScript 执行入口（子类实现具体逻辑）"""
	push_error("_run() must be implemented in subclass")
