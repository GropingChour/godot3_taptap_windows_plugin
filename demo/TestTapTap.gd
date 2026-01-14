extends Control

var sdk_initialized = false

func _ready():
	# The TapTap singleton is now available globally through AutoLoad
	# No need to get it from Engine - just use TapTap directly
	_log("[OK] TapTap GDScript wrapper loaded via AutoLoad")
	
	# Connect signals
	_connect_signals()
	_log("[OK] Signals connected")

func _connect_signals():
	# Connect to all TapTap signals
	# TapTap is always available as an AutoLoad
	
	# Login signals
	if TapTap.is_connected("onLoginSuccess", self, "_on_login_success"):
		TapTap.disconnect("onLoginSuccess", self, "_on_login_success")
	TapTap.connect("onLoginSuccess", self, "_on_login_success")
	
	if TapTap.is_connected("onLoginFail", self, "_on_login_failed"):
		TapTap.disconnect("onLoginFail", self, "_on_login_failed")
	TapTap.connect("onLoginFail", self, "_on_login_failed")
	
	# License signals
	if TapTap.is_connected("onLicenseSuccess", self, "_on_check_license_success"):
		TapTap.disconnect("onLicenseSuccess", self, "_on_check_license_success")
	TapTap.connect("onLicenseSuccess", self, "_on_check_license_success")
	
	if TapTap.is_connected("onLicenseFailed", self, "_on_check_license_failed"):
		TapTap.disconnect("onLicenseFailed", self, "_on_check_license_failed")
	TapTap.connect("onLicenseFailed", self, "_on_check_license_failed")
	
	# DLC signals
	if TapTap.is_connected("onDLCQueryResult", self, "_on_query_dlc_result"):
		TapTap.disconnect("onDLCQueryResult", self, "_on_query_dlc_result")
	TapTap.connect("onDLCQueryResult", self, "_on_query_dlc_result")
	
	if TapTap.is_connected("onDLCPurchaseResult", self, "_on_dlc_purchase_result"):
		TapTap.disconnect("onDLCPurchaseResult", self, "_on_dlc_purchase_result")
	TapTap.connect("onDLCPurchaseResult", self, "_on_dlc_purchase_result")

# Button callbacks
func _on_init_pressed():
	
	_log("[INFO] Initializing SDK...")
	_update_status("Initializing...")
	
	# Initialize SDK with your TapTap App credentials
	# Get these from TapTap Developer Center
	var client_id = "your_client_id_here"
	var client_token = "your_client_token_here"
	
	TapTap.initSdk(client_id, client_token, true, false)
	sdk_initialized = true
	_log("[OK] SDK initialized")
	_update_status("SDK Initialized")
	
	# Enable buttons after SDK initialization
	get_node("VBoxContainer/LoginButton").disabled = false
	get_node("VBoxContainer/CheckLicenseButton").disabled = false
	get_node("VBoxContainer/QueryDLCButton").disabled = false

func _on_login_pressed():
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Starting login...")
	_update_status("Logging in...")
	TapTap.login(true, false)

func _on_check_license_pressed():
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Checking license...")
	_update_status("Checking license...")
	TapTap.checkLicense(false)

func _on_query_dlc_pressed():
	
	if not sdk_initialized:
		_log("[ERROR] SDK not initialized, please initialize first")
		return
	
	_log("[INFO] Querying DLC...")
	_update_status("Querying DLC...")
	# Example DLC IDs - replace with your actual DLC IDs
	TapTap.queryDLC(["dlc_id_1", "dlc_id_2"])

# TapTap signal handlers
func _on_login_success():
	_log("[OK] Login successful")
	_update_status("Logged in")
	
	# Load user profile after successful login
	var profile = TapTap.getUserProfile()
	if not profile.has("error"):
		var user_name = profile.get("name", "Unknown")
		var open_id = profile.get("openId", "")
		_log("  User: %s (ID: %s)" % [user_name, open_id])

func _on_login_failed(message):
	_log("[ERROR] Login failed: %s" % message)
	_update_status("Login failed")

func _on_check_license_success():
	_log("[OK] License check: Valid")
	_update_status("License: Valid")

func _on_check_license_failed():
	_log("[ERROR] License check: Invalid")
	_update_status("License: Invalid")

func _on_query_dlc_result(query_result):
	_log("[OK] DLC query completed")
	_update_status("DLC list retrieved")
	
	if query_result.has("error"):
		_log("  Error: %s" % query_result.error)
		return
	
	if query_result.has("queryList"):
		_log("  DLC Status:")
		for dlc_id in query_result.queryList:
			var status = "Purchased" if query_result.queryList[dlc_id] == 1 else "Not Purchased"
			_log("    - %s: %s" % [dlc_id, status])
	else:
		_log("  Result: %s" % str(query_result))

func _on_dlc_purchase_result(sku_id, status):
	_log("[INFO] DLC purchase result for %s: %s" % [sku_id, status])
	if status == "DLC_PURCHASED":
		_log("[OK] Purchase successful!")
		_update_status("DLC Purchased")
	else:
		_log("[WARN] Purchase not completed: %s" % status)
		_update_status("Purchase failed")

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



