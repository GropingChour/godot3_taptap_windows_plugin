#include "godot3taptap.h"
#include <windows.h>

using namespace godot;

// Static instance
Godot3Taptap* Godot3Taptap::_singleton = nullptr;

void Godot3Taptap::_register_methods() {
    // 基础 API
    register_method("initSdk", &Godot3Taptap::initSdk);
    register_method("initSdkWithEncryptedToken", &Godot3Taptap::initSdkWithEncryptedToken);
    
    // 登录相关
    register_method("login", &Godot3Taptap::login);
    register_method("isLogin", &Godot3Taptap::isLogin);
    register_method("getUserProfile", &Godot3Taptap::getUserProfile);
    register_method("logout", &Godot3Taptap::logout);
    register_method("logoutThenRestart", &Godot3Taptap::logoutThenRestart);
    
    // 合规认证
    register_method("compliance", &Godot3Taptap::compliance);
    
    // 正版验证
    register_method("checkLicense", &Godot3Taptap::checkLicense);
    register_method("queryDLC", &Godot3Taptap::queryDLC);
    register_method("purchaseDLC", &Godot3Taptap::purchaseDLC);
    
    // IAP 内购
    register_method("queryProductDetailsAsync", &Godot3Taptap::queryProductDetailsAsync);
    register_method("launchBillingFlow", &Godot3Taptap::launchBillingFlow);
    register_method("finishPurchaseAsync", &Godot3Taptap::finishPurchaseAsync);
    register_method("queryUnfinishedPurchaseAsync", &Godot3Taptap::queryUnfinishedPurchaseAsync);
    
    // 工具方法
    register_method("showTip", &Godot3Taptap::showTip);
    register_method("restartApp", &Godot3Taptap::restartApp);
    
    // 云存档
    register_method("createArchive", &Godot3Taptap::createArchive);
    register_method("getArchiveList", &Godot3Taptap::getArchiveList);
    register_method("downloadArchiveData", &Godot3Taptap::downloadArchiveData);
    register_method("updateArchive", &Godot3Taptap::updateArchive);
    register_method("deleteArchive", &Godot3Taptap::deleteArchive);
    register_method("getArchiveCover", &Godot3Taptap::getArchiveCover);
    
    // 信号定义
    register_signal<Godot3Taptap>("onLoginSuccess");
    register_signal<Godot3Taptap>("onLoginFail", "message", GODOT_VARIANT_TYPE_STRING);
    register_signal<Godot3Taptap>("onLoginCancel");
    
    register_signal<Godot3Taptap>("onComplianceResult", "code", GODOT_VARIANT_TYPE_INT, "info", GODOT_VARIANT_TYPE_STRING);
    
    register_signal<Godot3Taptap>("onLicenseSuccess");
    register_signal<Godot3Taptap>("onLicenseFailed");
    
    register_signal<Godot3Taptap>("onDLCQueryResult", "query_result", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onDLCPurchaseResult", "sku_id", GODOT_VARIANT_TYPE_STRING, "status", GODOT_VARIANT_TYPE_INT);
    
    register_signal<Godot3Taptap>("onProductDetailsResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onPurchaseUpdated", "purchase_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onFinishPurchaseResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onQueryUnfinishedPurchaseResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onLaunchBillingFlowResult", "result_data", GODOT_VARIANT_TYPE_DICTIONARY);
    
    register_signal<Godot3Taptap>("onCloudSaveCallback", "result_code", GODOT_VARIANT_TYPE_INT);
    register_signal<Godot3Taptap>("onCreateArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onCreateArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onGetArchiveListSuccess", "archives", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onGetArchiveListFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onDownloadArchiveDataSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onDownloadArchiveDataFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onUpdateArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onUpdateArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onDeleteArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onDeleteArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<Godot3Taptap>("onGetArchiveCoverSuccess", "cover_data", GODOT_VARIANT_TYPE_POOL_BYTE_ARRAY);
    register_signal<Godot3Taptap>("onGetArchiveCoverFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
}

Godot3Taptap::Godot3Taptap() : is_initialized(false) {
    if (_singleton == nullptr) {
        _singleton = this;
    }
}

Godot3Taptap::~Godot3Taptap() {
    if (_singleton == this) {
        _singleton = nullptr;
    }
}

void Godot3Taptap::_init() {
    Godot::print("Godot3Taptap singleton initialized");
}

Godot3Taptap* Godot3Taptap::get_singleton() {
    return _singleton;
}

// Callback implementations
void Godot3Taptap::OnAuthorizeFinished(TapEventID eventID, void* data) {
    if (!Godot3Taptap::_singleton || eventID != TapEventID::AuthorizeFinished) {
        return;
    }
    
    AuthorizeFinishedResponse* response = (AuthorizeFinishedResponse*)data;
    
    if (response->is_cancel) {
        _singleton->emit_signal("onLoginCancel");
    } else if (response->error[0] != '\0') {
        // 授权失败，显示错误信息
        _singleton->emit_signal("onLoginFail", String(response->error));
    } else {
        // 授权成功，可以使用 token 信息
        Godot::print("Login successful");
        Godot::print(String("Token type: ") + String(response->token_type));
        Godot::print(String("Scope: ") + String(response->scope));
        _singleton->emit_signal("onLoginSuccess");
    }
}

void Godot3Taptap::OnGamePlayableStatusChanged(TapEventID eventID, void* data) {
    if (!Godot3Taptap::_singleton || eventID != TapEventID::GamePlayableStatusChanged) {
        return;
    }
    
    GamePlayableStatusChangedResponse* response = (GamePlayableStatusChangedResponse*)data;
    
    if (response->is_playable) {
        Godot::print("Game is now playable");
        _singleton->emit_signal("onLicenseSuccess");
    } else {
        Godot::print("Game is not playable (possible refund or block)");
        _singleton->emit_signal("onLicenseFailed");
    }
}

void Godot3Taptap::OnDLCPlayableStatusChanged(TapEventID eventID, void* data) {
    if (!Godot3Taptap::_singleton || eventID != TapEventID::DLCPlayableStatusChanged) {
        return;
    }
    
    DLCPlayableStatusChangedResponse* response = (DLCPlayableStatusChangedResponse*)data;
    
    String dlc_id = String(response->dlc_id);
    int status = response->is_playable ? 1 : 0;
    
    Godot::print(String("DLC ") + dlc_id + (response->is_playable ? " is now playable" : " is now not playable"));
    _singleton->emit_signal("onDLCPurchaseResult", dlc_id, status);
}

void Godot3Taptap::OnCloudSaveCallback(TapEventID eventID, void* data) {
    if (Godot3Taptap::_singleton) {
        _singleton->emit_signal("onCloudSaveCallback", 0);
    }
}
// ==================== 加密/解密工具 ====================

String Godot3Taptap::getDecryptKey() {
    // Use Godot ResourceLoader to load key config
    String config_path = "res://addons/godot3_taptap/bin/taptap_key_config.json";
    
    // Try to load the JSON config file using Godot's File class
    Ref<File> file;
    file.instance();
    
    if (file->file_exists(config_path)) {
        Error err = file->open(config_path, File::READ);
        if (err == Error::OK) {
            String content = file->get_as_text();
            file->close();
            
            // Parse JSON using Godot's JSON singleton
            JSON* json = JSON::get_singleton();
            Ref<JSONParseResult> parse_result = json->parse(content);
            
            if (parse_result->get_error() == Error::OK) {
                Variant result = parse_result->get_result();
                
                if (result.get_type() == Variant::DICTIONARY) {
                    Dictionary config = result;
                    
                    if (config.has("encryption_key")) {
                        String key = config["encryption_key"];
                        if (!key.empty()) {
                            Godot::print(String("Loaded decrypt key from: ") + config_path);
                            return key;
                        }
                    }
                }
            } else {
                Godot::print_error(String("Failed to parse JSON at line ") + String::num_int64(parse_result->get_error_line()) +
                                 ": " + parse_result->get_error_string(),
                                 "getDecryptKey", __FILE__, __LINE__);
            }
        }
    }
    
    // Fallback: use default key
    Godot::print(String("Using default decrypt key (config not found: ") + config_path + ")");
    return String("TapTapz9mdoNZSItSxJOvG");
}

String Godot3Taptap::decryptToken(const String& encryptedToken, const String& key) {
    if (encryptedToken.empty() || key.empty()) {
        return String("");
    }
    
    // Base64 decode
    static const char* base64_chars = 
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";
    
    PoolByteArray encrypted_bytes;
    int val = 0, valb = -8;
    
    CharString token_cs = encryptedToken.utf8();
    const char* token_str = token_cs.get_data();
    int token_len = token_cs.length();
    
    for (int i = 0; i < token_len; i++) {
        unsigned char c = token_str[i];
        if (c == '=') break;
        
        // Find char position in base64_chars
        const char* pos = nullptr;
        for (int j = 0; j < 64; j++) {
            if (base64_chars[j] == c) {
                pos = &base64_chars[j];
                break;
            }
        }
        if (!pos) continue;
        
        int char_idx = pos - base64_chars;
        val = (val << 6) + char_idx;
        valb += 6;
        if (valb >= 0) {
            encrypted_bytes.append((val >> valb) & 0xFF);
            valb -= 8;
        }
    }
    
    // XOR decrypt
    CharString key_cs = key.utf8();
    const char* key_str = key_cs.get_data();
    int key_len = key_cs.length();
    
    PoolByteArray decrypted;
    for (int i = 0; i < encrypted_bytes.size(); i++) {
        unsigned char decrypted_byte = encrypted_bytes[i] ^ key_str[i % key_len];
        decrypted.append(decrypted_byte);
    }
    
    // Convert to null-terminated char array
    PoolByteArray::Read r = decrypted.read();
    const uint8_t* bytes = r.ptr();
    int bytes_len = decrypted.size();
    
    // Allocate char buffer and copy
    char* result_buf = (char*)godot::api->godot_alloc(bytes_len + 1);
    if (!result_buf) {
        return String("");
    }
    
    for (int i = 0; i < bytes_len; i++) {
        result_buf[i] = (char)bytes[i];
    }
    result_buf[bytes_len] = '\0';
    
    String result = String(result_buf);
    godot::api->godot_free(result_buf);
    
    return result;
}
// ==================== 基础 API ====================

void Godot3Taptap::initSdk(String clientId, String clientToken, bool enableLog, bool withIAP) {
    if (is_initialized) {
        Godot::print("SDK already initialized");
        return;
    }
    
    ErrMsg errMsg = {0};
    
    // Check if restart is needed
    if (TapSDK_RestartAppIfNecessary(clientId.alloc_c_string())) {
        Godot::print("Game needs to restart. TapTap will relaunch the game.");
        return;
    }
    
    // Initialize SDK
    TapSDK_Init_Result result = TapSDK_Init(&errMsg, clientToken.alloc_c_string());
    
    switch (result) {
        case TapSDK_Init_Result::OK:
            is_initialized = true;
            Godot::print("SDK initialized successfully");
            
            // Register callbacks
            TapSDK_RegisterCallback(TapEventID::AuthorizeFinished, OnAuthorizeFinished);
            TapSDK_RegisterCallback(TapEventID::GamePlayableStatusChanged, OnGamePlayableStatusChanged);
            TapSDK_RegisterCallback(TapEventID::DLCPlayableStatusChanged, OnDLCPlayableStatusChanged);
            break;
            
        case TapSDK_Init_Result::NoPlatform:
            Godot::print_error("TapTap platform not found. Please download and install TapTap launcher.", 
                             "initSdk", __FILE__, __LINE__);
            Godot::print("Download: https://www.taptap.cn/mobile");
            break;
            
        case TapSDK_Init_Result::NotLaunchedByPlatform:
            Godot::print_error("Game was not launched by TapTap launcher. Please restart from TapTap.", 
                             "initSdk", __FILE__, __LINE__);
            break;
            
        case TapSDK_Init_Result::PlatformVersionMismatch:
            Godot::print_error("Platform version mismatch. Please update TapTap launcher and game to the latest version.", 
                             "initSdk", __FILE__, __LINE__);
            break;
            
        default:
            Godot::print_error(String("SDK initialization failed: ") + String(errMsg), 
                             "initSdk", __FILE__, __LINE__);
            Godot::print("Please close the game and restart from TapTap launcher.");
            break;
    }
}

void Godot3Taptap::initSdkWithEncryptedToken(String clientId, String encryptedToken, bool enableLog, bool withIAP) {
    // Load decryption key and decrypt token
    String key = getDecryptKey();
    if (key.empty()) {
        Godot::print_error("Failed to load decrypt key", "initSdkWithEncryptedToken", __FILE__, __LINE__);
        return;
    }
    
    String decrypted = decryptToken(encryptedToken, key);
    
    if (decrypted.empty()) {
        Godot::print_error("Failed to decrypt token", "initSdkWithEncryptedToken", __FILE__, __LINE__);
        return;
    }
    
    // Use decrypted token to initialize SDK
    initSdk(clientId, decrypted, enableLog, withIAP);
}

// ==================== 登录相关 ====================

void Godot3Taptap::login(bool useProfile, bool useFriends) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized. Please call initSdk first.", "login", __FILE__, __LINE__);
        emit_signal("onLoginFail", String("SDK not initialized"));
        return;
    }
    
    const char* scope = useProfile ? "public_profile" : "basic_info";
    
    TapUser_AsyncAuthorize_Result result = TapUser_AsyncAuthorize(scope);
    
    switch (result) {
        case TapUser_AsyncAuthorize_Result::OK:
            Godot::print("Authorization request sent, waiting for user confirmation...");
            break;
            
        case TapUser_AsyncAuthorize_Result::Failed:
            Godot::print_error("Failed to initiate authorization. Please retry.", "login", __FILE__, __LINE__);
            emit_signal("onLoginFail", String("Failed to initiate authorization. Possible network issue."));
            break;
            
        case TapUser_AsyncAuthorize_Result::InFlight:
            Godot::print("Authorization already in progress, please wait...");
            break;
            
        case TapUser_AsyncAuthorize_Result::Unknown:
        default:
            Godot::print_error("Authorization failed. Please check SDK initialization status.", "login", __FILE__, __LINE__);
            emit_signal("onLoginFail", String("Authorization failed. SDK may not be properly initialized."));
            break;
    }
}

bool Godot3Taptap::isLogin() {
    if (!is_initialized) return false;
    return true; // 实现需要根据 SDK 提供的接口
}

String Godot3Taptap::getUserProfile() {
    if (!is_initialized) {
        return "{}";
    }
    
    // 这需要调用 Godot3Taptap SDK 的获取用户信息接口
    // 返回 JSON 格式字符串
    return "{}";
}

void Godot3Taptap::logout() {
    if (!is_initialized) return;
    
    Godot::print("User logged out");
}

void Godot3Taptap::logoutThenRestart() {
    if (!is_initialized) return;
    
    logout();
    restartApp();
}

// ==================== 合规认证 ====================

void Godot3Taptap::compliance() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "compliance", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Starting compliance check");
}

// ==================== 正版验证 ====================

void Godot3Taptap::checkLicense(bool forceCheck) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "checkLicense", __FILE__, __LINE__);
        return;
    }
    
    // Check if game is playable
    if (TapApps_IsOwned()) {
        emit_signal("onLicenseSuccess");
    } else {
        emit_signal("onLicenseFailed");
    }
}

void Godot3Taptap::queryDLC(Array skuIds) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "queryDLC", __FILE__, __LINE__);
        return;
    }
    
    Dictionary query_result;
    query_result["code"] = 0;
    query_result["codeName"] = "QUERY_RESULT_OK";
    
    Dictionary queryList;
    for (int i = 0; i < skuIds.size(); i++) {
        String skuId = skuIds[i];
        queryList[skuId] = TapDLC_IsOwned(skuId.alloc_c_string()) ? 1 : 0;
    }
    
    query_result["queryList"] = queryList;
    emit_signal("onDLCQueryResult", query_result);
}

void Godot3Taptap::purchaseDLC(String skuId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "purchaseDLC", __FILE__, __LINE__);
        return;
    }
    
    TapDLC_ShowStore(skuId.alloc_c_string());
}

// ==================== IAP 内购 ====================

void Godot3Taptap::queryProductDetailsAsync(Array products) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "queryProductDetailsAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Querying product details");
}

void Godot3Taptap::launchBillingFlow(String productId, String obfuscatedAccountId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "launchBillingFlow", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Launching billing flow");
}

void Godot3Taptap::finishPurchaseAsync(String orderId, String purchaseToken) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "finishPurchaseAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Finishing purchase");
}

void Godot3Taptap::queryUnfinishedPurchaseAsync() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "queryUnfinishedPurchaseAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Querying unfinished purchases");
}

// ==================== 工具方法 ====================

void Godot3Taptap::showTip(String text) {
    Godot::print(String("Tip: ") + text);
    
    // 在 Windows 上显示 Toast 通知
    // 这可以使用 Windows API 或 Godot 的通知系统
}

void Godot3Taptap::restartApp() {
    Godot::print("Restarting application");
    
    // 获取当前进程的可执行文件路径
    char exe_path[MAX_PATH];
    GetModuleFileNameA(NULL, exe_path, MAX_PATH);
    
    // 重启应用
    ShellExecuteA(NULL, "open", exe_path, NULL, NULL, SW_SHOW);
    
    // 关闭当前应用
    exit(0);
}

// ==================== 云存档 ====================

void Godot3Taptap::createArchive(Dictionary metadata, String archiveFilePath, String archiveCoverPath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "createArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Creating archive");
}

void Godot3Taptap::getArchiveList() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "getArchiveList", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Getting archive list");
}

void Godot3Taptap::downloadArchiveData(String archiveUuid, String archiveFileId, String localArchivePath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "downloadArchiveData", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Downloading archive data");
}

void Godot3Taptap::updateArchive(String archiveUuid, Dictionary metadata, String archiveFilePath, String archiveCoverPath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "updateArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Updating archive");
}

void Godot3Taptap::deleteArchive(String archiveUuid) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "deleteArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Deleting archive");
}

void Godot3Taptap::getArchiveCover(String archiveUuid, String archiveFileId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "getArchiveCover", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Getting archive cover");
}
