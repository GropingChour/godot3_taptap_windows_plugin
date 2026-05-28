extends Control
# TestTapTap.gd - TapTap SDK Test Demo (with Achievement Tests)
#
# This script tests all TapTap SDK features including:
# - SDK Initialization
# - User Login/Logout
# - License Verification
# - DLC Query/Purchase
# - Cloud Save (Archive)
# - Achievements (NEW)

var log_lines := []
var log_max_lines := 50

func _ready():
	# Connect TapTap signals
	_connect_tap_signals()
	_add_log("=== TapTap SDK Test Demo ===")
	_add_log("Platform: " + OS.get_name())
	_add_log("Ready. Press buttons to test.")

func _connect_tap_signals():
	# Init signals
	TapTap.connect("onInitSuccess", self, "_on_init_success")
	TapTap.connect("onInitFailed", self, "_on_init_failed")
	# Login signals
	TapTap.connect("onLoginSuccess", self, "_on_login_success")
	TapTap.connect("onLoginFail", self, "_on_login_fail")
	TapTap.connect("onLoginCancel", self, "_on_login_cancel")
	# License signals
	TapTap.connect("onLicenseSuccess", self, "_on_license_success")
	TapTap.connect("onLicenseFailed", self, "_on_license_failed")
	# DLC signals
	TapTap.connect("onDLCPurchaseResult", self, "_on_dlc_purchase_result")
	# Cloud Save signals
	TapTap.connect("onCreateArchiveSuccess", self, "_on_create_archive_success")
	TapTap.connect("onCreateArchiveFailed", self, "_on_create_archive_failed")
	TapTap.connect("onGetArchiveListSuccess", self, "_on_get_archive_list_success")
	TapTap.connect("onGetArchiveListFailed", self, "_on_get_archive_list_failed")
	# Achievement signals
	TapTap.connect("onAchievementUnlockSuccess", self, "_on_achievement_unlock_success")
	TapTap.connect("onAchievementUnlockFailed", self, "_on_achievement_unlock_failed")
	TapTap.connect("onAchievementIncrementSuccess", self, "_on_achievement_increment_success")
	TapTap.connect("onAchievementIncrementFailed", self, "_on_achievement_increment_failed")

func _add_log(text: String):
	var timestamp = OS.get_time()
	var ts = "%02d:%02d:%02d" % [timestamp.hour, timestamp.minute, timestamp.second]
	log_lines.push_front("[%s] %s" % [ts, text])
	if log_lines.size() > log_max_lines:
		log_lines.pop_back()
	_update_log_display()

func _update_log_display():
	var log_label = $VBoxContainer/LogLabel as Label
	if log_label:
		log_label.text = ""
		for i in range(min(log_lines.size(), 20)):
			log_label.text += log_lines[i] + "\n"

# ==================== Button Handlers ====================

func _on_InitButton_pressed():
	_add_log(">>> Initializing SDK...")
	# Use your actual client ID and token here
	var client_id = "your_client_id"
	var client_token = "your_client_token"
	var succ = TapTap.initSdk(client_id, client_token, true, false)
	if not succ:
		_add_log("[ERROR] initSdk returned false")
	$VBoxContainer/StatusLabel.text = "Status: Initializing..."

func _on_LoginButton_pressed():
	_add_log(">>> Logging in...")
	TapTap.login(true, false)
	$VBoxContainer/StatusLabel.text = "Status: Logging in..."

func _on_LogoutButton_pressed():
	_add_log(">>> Logging out...")
	TapTap.logout()
	$VBoxContainer/StatusLabel.text = "Status: Logged out"

func _on_LicenseButton_pressed():
	_add_log(">>> Checking license...")
	TapTap.checkLicense(false)

func _on_DLCButton_pressed():
	_add_log(">>> Querying DLC...")
	TapTap.queryDLC(["test_dlc_001", "test_dlc_002"])

func _on_CloudSaveButton_pressed():
	_add_log(">>> Getting archive list...")
	TapTap.getArchiveList()

# ==================== Achievement Button Handlers ====================

func _on_UnlockAchievementButton_pressed():
	_add_log(">>> Unlocking achievement: achievement_test_001")
	TapTap.unlockAchievement("achievement_test_001")

func _on_IncrementAchievementButton_pressed():
	_add_log(">>> Incrementing achievement: achievement_steps_001 (+1)")
	TapTap.incrementAchievement("achievement_steps_001", 1)

func _on_ShowAchievementsButton_pressed():
	_add_log(">>> Opening achievement page...")
	TapTap.showAchievements()

# ==================== Signal Handlers ====================

func _on_init_success():
	_add_log("[OK] SDK Initialized successfully")
	$VBoxContainer/StatusLabel.text = "Status: Initialized"

func _on_init_failed(error_code: int, error_message: String):
	_add_log("[ERROR] SDK Init failed: [%d] %s" % [error_code, error_message])
	$VBoxContainer/StatusLabel.text = "Status: Init Failed"

func _on_login_success():
	_add_log("[OK] Login success")
	$VBoxContainer/StatusLabel.text = "Status: Logged in"

func _on_login_fail(message: String):
	_add_log("[ERROR] Login failed: " + message)
	$VBoxContainer/StatusLabel.text = "Status: Login Failed"

func _on_login_cancel():
	_add_log("[INFO] Login cancelled")
	$VBoxContainer/StatusLabel.text = "Status: Login Cancelled"

func _on_license_success():
	_add_log("[OK] License verified - game is playable")

func _on_license_failed():
	_add_log("[ERROR] License verification failed")

func _on_dlc_purchase_result(sku_id: String, status: int):
	_add_log("[DLC] %s -> status: %d" % [sku_id, status])

func _on_create_archive_success(data: Dictionary):
	_add_log("[CloudSave] Archive created: " + str(data.get("archive", {}).get("name", "unknown")))

func _on_create_archive_failed(data: Dictionary):
	_add_log("[CloudSave] Create failed: " + str(data.get("message", "unknown")))

func _on_get_archive_list_success(data: Dictionary):
	var count = data.get("count", 0)
	_add_log("[CloudSave] Archive list: %d archives" % count)

func _on_get_archive_list_failed(data: Dictionary):
	_add_log("[CloudSave] List failed: " + str(data.get("message", "unknown")))

# ==================== Achievement Signal Handlers ====================

func _on_achievement_unlock_success(data: Dictionary):
	var achievement = data.get("achievement", {})
	var name = achievement.get("name", "unknown")
	var newly = achievement.get("newly_unlocked", false)
	var steps = achievement.get("current_steps", 0)
	_add_log("[Achievement] Unlock SUCCESS: %s (newly: %s, steps: %d)" % [name, newly, steps])
	
	if data.has("platinum_achievement"):
		var plat = data["platinum_achievement"]
		_add_log("[Achievement] Platinum unlocked: %s" % plat.get("name", "unknown"))

func _on_achievement_unlock_failed(data: Dictionary):
	var code = data.get("code", -1)
	var msg = data.get("message", "unknown")
	_add_log("[Achievement] Unlock FAILED: [%d] %s" % [code, msg])

func _on_achievement_increment_success(data: Dictionary):
	var achievement = data.get("achievement", {})
	var name = achievement.get("name", "unknown")
	var newly = achievement.get("newly_unlocked", false)
	var steps = achievement.get("current_steps", 0)
	_add_log("[Achievement] Increment SUCCESS: %s (newly unlocked: %s, total steps: %d)" % [name, newly, steps])

func _on_achievement_increment_failed(data: Dictionary):
	var code = data.get("code", -1)
	var msg = data.get("message", "unknown")
	_add_log("[Achievement] Increment FAILED: [%d] %s" % [code, msg])
