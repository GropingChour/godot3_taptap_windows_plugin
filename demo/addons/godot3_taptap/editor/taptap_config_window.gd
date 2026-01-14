tool
extends WindowDialog

# TapTap 加密配置图形界面
# 提供可视化的密钥管理和 Token 加密功能

# 工具脚本引用
var random_key_tool = preload("res://addons/godot3_taptap/editor/generate_random_key.gd").new()
var encrypt_tool = preload("res://addons/godot3_taptap/editor/encrypt_token.gd").new()
var windows_tool = preload("res://addons/godot3_taptap/editor/generate_key_windows.gd").new()
var android_tool = preload("res://addons/godot3_taptap/editor/generate_key_android.gd").new()
var ios_tool = preload("res://addons/godot3_taptap/editor/generate_key_ios.gd").new()

# UI 控件
var client_token_input: LineEdit
var encryption_key_input: LineEdit
var encrypted_output: TextEdit
var status_label: Label

# 按钮
var btn_load_config: Button
var btn_save_config: Button
var btn_generate_key: Button
var btn_encrypt: Button
var btn_save_windows: Button
var btn_save_android: Button
var btn_save_ios: Button

func _init():
	set_title("TapTap 加密配置工具")
	set_resizable(true)
	rect_min_size = Vector2(800, 600)
	call_deferred("_setup_ui")

func _setup_ui():
	_create_ui()
	_connect_signals()
	_load_config_auto()

func _create_ui():
	var vbox = VBoxContainer.new()
	add_child(vbox)
	vbox.set_anchors_and_margins_preset(Control.PRESET_WIDE)
	vbox.add_constant_override("separation", 10)
	
	# 标题
	var title = Label.new()
	title.text = "🔐 TapTap Token 加密配置"
	title.align = Label.ALIGN_CENTER
	title.add_font_override("font", _get_large_font())
	vbox.add_child(title)
	
	var separator1 = HSeparator.new()
	vbox.add_child(separator1)
	
	# 配置区域
	var config_group = _create_config_section()
	vbox.add_child(config_group)
	
	var separator2 = HSeparator.new()
	vbox.add_child(separator2)
	
	# 密钥生成区域
	var key_group = _create_key_section()
	vbox.add_child(key_group)
	
	var separator3 = HSeparator.new()
	vbox.add_child(separator3)
	
	# 加密区域
	var encrypt_group = _create_encrypt_section()
	vbox.add_child(encrypt_group)
	
	var separator4 = HSeparator.new()
	vbox.add_child(separator4)
	
	# 平台保存区域
	var platform_group = _create_platform_section()
	vbox.add_child(platform_group)
	
	# 状态栏
	status_label = Label.new()
	status_label.text = "就绪"
	status_label.align = Label.ALIGN_CENTER
	vbox.add_child(status_label)

func _create_config_section() -> VBoxContainer:
	var group = VBoxContainer.new()
	
	var label = Label.new()
	label.text = "📋 配置管理"
	label.add_font_override("font", _get_bold_font())
	group.add_child(label)
	
	# Client Token 输入
	var token_hbox = HBoxContainer.new()
	var token_label = Label.new()
	token_label.text = "Client Token:"
	token_label.rect_min_size.x = 120
	token_hbox.add_child(token_label)
	
	client_token_input = LineEdit.new()
	client_token_input.placeholder_text = "从 TapTap 开发者中心获取"
	client_token_input.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	token_hbox.add_child(client_token_input)
	group.add_child(token_hbox)
	
	# 加密密钥输入
	var key_hbox = HBoxContainer.new()
	var key_label = Label.new()
	key_label.text = "加密密钥:"
	key_label.rect_min_size.x = 120
	key_hbox.add_child(key_label)
	
	encryption_key_input = LineEdit.new()
	encryption_key_input.placeholder_text = "TapTap + 16位字符"
	encryption_key_input.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	key_hbox.add_child(encryption_key_input)
	group.add_child(key_hbox)
	
	# 配置按钮
	var btn_hbox = HBoxContainer.new()
	btn_hbox.alignment = BoxContainer.ALIGN_CENTER
	
	btn_load_config = Button.new()
	btn_load_config.text = "📂 加载配置"
	btn_hbox.add_child(btn_load_config)
	
	btn_save_config = Button.new()
	btn_save_config.text = "💾 保存配置"
	btn_hbox.add_child(btn_save_config)
	
	group.add_child(btn_hbox)
	
	return group

func _create_key_section() -> VBoxContainer:
	var group = VBoxContainer.new()
	
	var label = Label.new()
	label.text = "🎲 密钥生成"
	label.add_font_override("font", _get_bold_font())
	group.add_child(label)
	
	var hint = Label.new()
	hint.text = "点击按钮生成随机密钥，自动填入上方密钥输入框"
	hint.modulate = Color(0.7, 0.7, 0.7)
	group.add_child(hint)
	
	btn_generate_key = Button.new()
	btn_generate_key.text = "🎲 生成随机密钥"
	group.add_child(btn_generate_key)
	
	return group

func _create_encrypt_section() -> VBoxContainer:
	var group = VBoxContainer.new()
	
	var label = Label.new()
	label.text = "🔐 Token 加密"
	label.add_font_override("font", _get_bold_font())
	group.add_child(label)
	
	var hint = Label.new()
	hint.text = "使用上方的 Client Token 和密钥生成加密 Token"
	hint.modulate = Color(0.7, 0.7, 0.7)
	group.add_child(hint)
	
	btn_encrypt = Button.new()
	btn_encrypt.text = "🔒 生成加密 Token"
	group.add_child(btn_encrypt)
	
	var output_label = Label.new()
	output_label.text = "加密结果："
	group.add_child(output_label)
	
	encrypted_output = TextEdit.new()
	encrypted_output.rect_min_size.y = 80
	encrypted_output.readonly = true
	encrypted_output.wrap_enabled = true
	group.add_child(encrypted_output)
	
	var usage_label = Label.new()
	usage_label.text = "📝 使用方法：TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)"
	usage_label.autowrap = true
	usage_label.modulate = Color(0.5, 0.8, 1.0)
	group.add_child(usage_label)
	
	return group

func _create_platform_section() -> VBoxContainer:
	var group = VBoxContainer.new()
	
	var label = Label.new()
	label.text = "💾 平台密钥文件"
	label.add_font_override("font", _get_bold_font())
	group.add_child(label)
	
	var hint = Label.new()
	hint.text = "将上方配置的密钥保存到对应平台的密钥文件"
	hint.modulate = Color(0.7, 0.7, 0.7)
	group.add_child(hint)
	
	var btn_hbox = HBoxContainer.new()
	btn_hbox.alignment = BoxContainer.ALIGN_CENTER
	
	btn_save_windows = Button.new()
	btn_save_windows.text = "💾 保存 Windows 密钥"
	btn_hbox.add_child(btn_save_windows)
	
	btn_save_android = Button.new()
	btn_save_android.text = "💾 保存 Android 密钥"
	btn_hbox.add_child(btn_save_android)
	
	btn_save_ios = Button.new()
	btn_save_ios.text = "💾 保存 iOS 密钥"
	btn_hbox.add_child(btn_save_ios)
	
	group.add_child(btn_hbox)
	
	return group

func _connect_signals():
	btn_load_config.connect("pressed", self, "_on_load_config_pressed")
	btn_save_config.connect("pressed", self, "_on_save_config_pressed")
	btn_generate_key.connect("pressed", self, "_on_generate_key_pressed")
	btn_encrypt.connect("pressed", self, "_on_encrypt_pressed")
	btn_save_windows.connect("pressed", self, "_on_save_windows_pressed")
	btn_save_android.connect("pressed", self, "_on_save_android_pressed")
	btn_save_ios.connect("pressed", self, "_on_save_ios_pressed")

# ==================== 事件处理 ====================

func _load_config_auto():
	"""自动加载配置"""
	var config = encrypt_tool.load_config()
	if config.empty():
		status_label.text = "⚠️ 配置文件不存在或为空"
		return
	
	client_token_input.text = config.get("client_token", "")
	encryption_key_input.text = config.get("encryption_key", "TapTapz9mdoNZSItSxJOvG")
	status_label.text = "✅ 配置已加载"

func _on_load_config_pressed():
	"""加载配置按钮"""
	_load_config_auto()

func _on_save_config_pressed():
	"""保存配置按钮"""
	var config = {
		"client_token": client_token_input.text.strip_edges(),
		"encryption_key": encryption_key_input.text.strip_edges(),
		"_comments": {
			"client_token": "从 TapTap 开发者中心获取的 Client Token（明文）",
			"encryption_key": "用于加密 Token 的密钥，可通过生成随机密钥获取"
		}
	}
	
	if encrypt_tool.save_config(config):
		status_label.text = "✅ 配置已保存"
		status_label.modulate = Color.green
	else:
		status_label.text = "❌ 保存失败"
		status_label.modulate = Color.red

func _on_generate_key_pressed():
	"""生成随机密钥按钮"""
	var new_key = random_key_tool.generate_and_return_key()
	encryption_key_input.text = new_key
	status_label.text = "✅ 已生成新密钥: " + new_key
	status_label.modulate = Color.green

func _on_encrypt_pressed():
	"""加密 Token 按钮"""
	var token = client_token_input.text.strip_edges()
	var key = encryption_key_input.text.strip_edges()
	
	if token.empty():
		status_label.text = "❌ 请输入 Client Token"
		status_label.modulate = Color.red
		return
	
	if key.empty():
		status_label.text = "❌ 请输入加密密钥"
		status_label.modulate = Color.red
		return
	
	var result = encrypt_tool.encrypt_custom(token, key)
	
	if result["success"]:
		encrypted_output.text = result["encrypted_token"]
		status_label.text = "✅ 加密成功！"
		status_label.modulate = Color.green
	else:
		encrypted_output.text = ""
		status_label.text = "❌ 加密失败: " + result["error"]
		status_label.modulate = Color.red

func _on_save_windows_pressed():
	"""保存 Windows 密钥按钮"""
	var key = encryption_key_input.text.strip_edges()
	
	if key.empty():
		status_label.text = "❌ 请输入加密密钥"
		status_label.modulate = Color.red
		return
	
	var result = windows_tool.generate_and_save_custom_key(key)
	
	if result["success"]:
		status_label.text = "✅ Windows 密钥已保存: " + result["file_path"]
		status_label.modulate = Color.green
	else:
		status_label.text = "❌ 保存失败: " + result["error"]
		status_label.modulate = Color.red

func _on_save_android_pressed():
	"""保存 Android 密钥按钮"""
	var key = encryption_key_input.text.strip_edges()
	
	if key.empty():
		status_label.text = "❌ 请输入加密密钥"
		status_label.modulate = Color.red
		return
	
	# 临时设置密钥
	var old_key = encrypt_tool.get_encryption_key()
	encrypt_tool.set_encryption_key(key)
	
	var result = android_tool.generate_and_save_key_from_config()
	
	# 恢复密钥
	encrypt_tool.set_encryption_key(old_key)
	
	if result["success"]:
		var paths = PoolStringArray(result["file_paths"]).join(", ")
		status_label.text = "✅ Android 密钥已保存: " + paths
		status_label.modulate = Color.green
	else:
		status_label.text = "❌ 保存失败: " + result["error"]
		status_label.modulate = Color.red

func _on_save_ios_pressed():
	"""保存 iOS 密钥按钮"""
	var key = encryption_key_input.text.strip_edges()
	
	if key.empty():
		status_label.text = "❌ 请输入加密密钥"
		status_label.modulate = Color.red
		return
	
	# 临时设置密钥
	var old_key = encrypt_tool.get_encryption_key()
	encrypt_tool.set_encryption_key(key)
	
	var result = ios_tool.generate_and_save_key_from_config()
	
	# 恢复密钥
	encrypt_tool.set_encryption_key(old_key)
	
	if result["success"]:
		status_label.text = "✅ iOS 密钥已保存: " + result["file_path"]
		status_label.modulate = Color.green
	else:
		status_label.text = "❌ 保存失败: " + result["error"]
		status_label.modulate = Color.red

# ==================== 辅助方法 ====================

func _get_large_font():
	var font = DynamicFont.new()
	var font_data = DynamicFontData.new()
	# 使用系统字体或默认字体
	font.size = 18
	return font

func _get_bold_font():
	var font = DynamicFont.new()
	font.size = 14
	return font
