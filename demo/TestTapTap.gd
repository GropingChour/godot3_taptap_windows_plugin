extends Control

var taptap = null
var sdk_initialized = false

func _ready():
	# Get the TapTap singleton instance
	taptap = TapTap
	
	# Connect signals if TapTap is available
	if taptap != null:
		_connect_signals()
		_log("[OK] TapTap singleton acquired")
	else:
		_log("[ERROR] Failed to get TapTap singleton")
		_update_status("Error: Cannot get TapTap singleton")

func _connect_signals():
	"""Connect to all TapTap signals"""
	if not taptap:
		return
	
	# SDK signals
	if taptap.is_connected("sdk_initialized", self, "_on_sdk_initialized"):
		taptap.disconnect("sdk_initialized", self, "_on_sdk_initialized")
	taptap.connect("sdk_initialized", self, "_on_sdk_initialized")
	
	# Login signals
	if taptap.is_connected("login_success", self, "_on_login_success"):
		taptap.disconnect("login_success", self, "_on_login_success")
	taptap.connect("login_success", self, "_on_login_success")
	
	if taptap.is_connected("login_failed", self, "_on_login_failed"):
		taptap.disconnect("login_failed", self, "_on_login_failed")
	taptap.connect("login_failed", self, "_on_login_failed")
	
	# License signals
	if taptap.is_connected("check_license_success", self, "_on_check_license_success"):
		taptap.disconnect("check_license_success", self, "_on_check_license_success")
	taptap.connect("check_license_success", self, "_on_check_license_success")
	
	if taptap.is_connected("check_license_failed", self, "_on_check_license_failed"):
		taptap.disconnect("check_license_failed", self, "_on_check_license_failed")
	taptap.connect("check_license_failed", self, "_on_check_license_failed")
	
	# DLC signals
	if taptap.is_connected("query_dlc_success", self, "_on_query_dlc_success"):
		taptap.disconnect("query_dlc_success", self, "_on_query_dlc_success")
	taptap.connect("query_dlc_success", self, "_on_query_dlc_success")
	
	if taptap.is_connected("query_dlc_failed", self, "_on_query_dlc_failed"):
		taptap.disconnect("query_dlc_failed", self, "_on_query_dlc_failed")
	taptap.connect("query_dlc_failed", self, "_on_query_dlc_failed")

# Button callbacks
func _on_init_pressed():
	if not taptap:
		_log("[ERROR] TapTap not initialized")
		return
	
	_log("[INFO] Initializing SDK...")
	_update_status("Initializing...")
	
	# Initialize SDK with your AppID
	# Change these to your actual TapTap App credentials
	var app_id = "your_app_id_here"
	var channel = "unknown"
	
	taptap.init_sdk(app_id, channel)

func _on_login_pressed():
	if not taptap:
		return
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Starting login...")
	_update_status("Logging in...")
	taptap.login()

func _on_check_license_pressed():
	if not taptap:
		return
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Checking license...")
	_update_status("Checking license...")
	taptap.check_license()

func _on_query_dlc_pressed():
	if not taptap:
		return
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Querying DLC...")
	_update_status("Querying DLC...")
	taptap.query_dlc()

# TapTap signal handlers
func _on_sdk_initialized():
	sdk_initialized = true
	_log("[OK] SDK initialized successfully")
	_update_status("SDK Initialized")
	
	# Enable buttons after SDK initialization
	get_node("VBoxContainer/LoginButton").disabled = false
	get_node("VBoxContainer/CheckLicenseButton").disabled = false
	get_node("VBoxContainer/QueryDLCButton").disabled = false

func _on_login_success(user_id, user_name):
	_log("[OK] Login successful: %s (%s)" % [user_name, user_id])
	_update_status("Logged in: %s" % user_name)

func _on_login_failed(error_code, error_msg):
	_log("[ERROR] Login failed: [%d] %s" % [error_code, error_msg])
	_update_status("Login failed: %s" % error_msg)

func _on_check_license_success(is_valid):
	if is_valid:
		_log("[OK] License check: Valid")
		_update_status("License: Valid")
	else:
		_log("[WARN] License check: Invalid")
		_update_status("License: Invalid")

func _on_check_license_failed(error_code, error_msg):
	_log("[ERROR] License check failed: [%d] %s" % [error_code, error_msg])
	_update_status("Check failed: %s" % error_msg)

func _on_query_dlc_success(dlc_data):
	_log("[OK] DLC query successful")
	_update_status("DLC list retrieved")
	# dlc_data is a dictionary with DLC information
	_log("  DLC data: %s" % str(dlc_data))

func _on_query_dlc_failed(error_code, error_msg):
	_log("[ERROR] DLC query failed: [%d] %s" % [error_code, error_msg])
	_update_status("DLC query failed: %s" % error_msg)

# Utility functions
func _update_status(text):
	get_node("VBoxContainer/StatusLabel").text = "Status: " + text

func _log(message):
	var log_node = get_node("VBoxContainer/LogOutput")
	var current_text = log_node.text
	var timestamp = Time.get_ticks_msec() if has_method("get_ticks_msec") else OS.get_ticks_msec()
	log_node.text = current_text + message + "\n"
	# Auto-scroll to bottom
	log_node.cursor_set_line(log_node.get_line_count() - 1)

