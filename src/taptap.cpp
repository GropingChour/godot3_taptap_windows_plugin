#include "taptap.h"
#include <iostream>
#include <sstream>
#include <map>
#include <windows.h>

using namespace godot;

// Static instance
TapTap* TapTap::_singleton = nullptr;

// Callback storage for handling async operations
static std::map<std::string, Variant> g_pending_responses;

void TapTap::_register_methods() {
    // 基础 API
    register_method("initSdk", &TapTap::initSdk);
    register_method("initSdkWithEncryptedToken", &TapTap::initSdkWithEncryptedToken);
    
    // 登录相关
    register_method("login", &TapTap::login);
    register_method("isLogin", &TapTap::isLogin);
    register_method("getUserProfile", &TapTap::getUserProfile);
    register_method("logout", &TapTap::logout);
    register_method("logoutThenRestart", &TapTap::logoutThenRestart);
    
    // 合规认证
    register_method("compliance", &TapTap::compliance);
    
    // 正版验证
    register_method("checkLicense", &TapTap::checkLicense);
    register_method("queryDLC", &TapTap::queryDLC);
    register_method("purchaseDLC", &TapTap::purchaseDLC);
    
    // IAP 内购
    register_method("queryProductDetailsAsync", &TapTap::queryProductDetailsAsync);
    register_method("launchBillingFlow", &TapTap::launchBillingFlow);
    register_method("finishPurchaseAsync", &TapTap::finishPurchaseAsync);
    register_method("queryUnfinishedPurchaseAsync", &TapTap::queryUnfinishedPurchaseAsync);
    
    // 工具方法
    register_method("showTip", &TapTap::showTip);
    register_method("restartApp", &TapTap::restartApp);
    
    // 云存档
    register_method("createArchive", &TapTap::createArchive);
    register_method("getArchiveList", &TapTap::getArchiveList);
    register_method("downloadArchiveData", &TapTap::downloadArchiveData);
    register_method("updateArchive", &TapTap::updateArchive);
    register_method("deleteArchive", &TapTap::deleteArchive);
    register_method("getArchiveCover", &TapTap::getArchiveCover);
    
    // 信号定义
    register_signal<TapTap>("onLoginSuccess");
    register_signal<TapTap>("onLoginFail", "message", GODOT_VARIANT_TYPE_STRING);
    register_signal<TapTap>("onLoginCancel");
    
    register_signal<TapTap>("onComplianceResult", "code", GODOT_VARIANT_TYPE_INT, "info", GODOT_VARIANT_TYPE_STRING);
    
    register_signal<TapTap>("onLicenseSuccess");
    register_signal<TapTap>("onLicenseFailed");
    
    register_signal<TapTap>("onDLCQueryResult", "query_result", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onDLCPurchaseResult", "sku_id", GODOT_VARIANT_TYPE_STRING, "status", GODOT_VARIANT_TYPE_INT);
    
    register_signal<TapTap>("onProductDetailsResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onPurchaseUpdated", "purchase_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onFinishPurchaseResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onQueryUnfinishedPurchaseResponse", "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onLaunchBillingFlowResult", "result_data", GODOT_VARIANT_TYPE_DICTIONARY);
    
    register_signal<TapTap>("onCloudSaveCallback", "result_code", GODOT_VARIANT_TYPE_INT);
    register_signal<TapTap>("onCreateArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onCreateArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onGetArchiveListSuccess", "archives", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onGetArchiveListFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onDownloadArchiveDataSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onDownloadArchiveDataFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onUpdateArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onUpdateArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onDeleteArchiveSuccess", "archive_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onDeleteArchiveFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
    register_signal<TapTap>("onGetArchiveCoverSuccess", "cover_data", GODOT_VARIANT_TYPE_POOL_BYTE_ARRAY);
    register_signal<TapTap>("onGetArchiveCoverFailed", "error_data", GODOT_VARIANT_TYPE_DICTIONARY);
}

TapTap::TapTap() : is_initialized(false) {
    if (_singleton == nullptr) {
        _singleton = this;
    }
}

TapTap::~TapTap() {
    if (_singleton == this) {
        _singleton = nullptr;
    }
}

void TapTap::_init() {
    Godot::print("TapTap singleton initialized");
}

TapTap* TapTap::get_singleton() {
    return _singleton;
}

// Callback implementations
void TapTap::OnAuthorizeFinished(TapEventID eventID, void* data) {
    if (TapTap::_singleton) {
        // Handle authorize finished - emit signals based on response
        _singleton->emit_signal("onLoginSuccess");
    }
}

void TapTap::OnGamePlayableStatusChanged(TapEventID eventID, void* data) {
    if (TapTap::_singleton) {
        // Handle game playable status change
        _singleton->emit_signal("onLicenseSuccess");
    }
}

void TapTap::OnDLCPlayableStatusChanged(TapEventID eventID, void* data) {
    if (TapTap::_singleton) {
        // Handle DLC status change
        Dictionary result;
        result["code"] = 0;
        _singleton->emit_signal("onDLCQueryResult", result);
    }
}

void TapTap::OnCloudSaveCallback(TapEventID eventID, void* data) {
    if (TapTap::_singleton) {
        _singleton->emit_signal("onCloudSaveCallback", 0);
    }
}

// ==================== 基础 API ====================

void TapTap::initSdk(String clientId, String clientToken, bool enableLog, bool withIAP) {
    if (is_initialized) {
        Godot::print("SDK already initialized");
        return;
    }
    
    ErrMsg errMsg = {0};
    
    // Check if restart is needed
    if (TapSDK_RestartAppIfNecessary(clientId.alloc_c_string())) {
        Godot::print("SDK restart needed");
        return;
    }
    
    // Initialize SDK
    TapSDK_Init_Result result = TapSDK_Init(&errMsg, clientToken.alloc_c_string());
    
    if (result == TapSDK_Init_Result::OK) {
        is_initialized = true;
        Godot::print("TapTap SDK initialized successfully");
        
        // Register callbacks
        TapSDK_RegisterCallback(TapEventID::AuthorizeFinished, OnAuthorizeFinished);
        TapSDK_RegisterCallback(TapEventID::GamePlayableStatusChanged, OnGamePlayableStatusChanged);
        TapSDK_RegisterCallback(TapEventID::DLCPlayableStatusChanged, OnDLCPlayableStatusChanged);
        
    } else {
        std::string error_msg = "TapTap SDK initialization failed: ";
        error_msg += errMsg;
        Godot::print(error_msg.c_str());
    }
}

void TapTap::initSdkWithEncryptedToken(String clientId, String encryptedToken, bool enableLog, bool withIAP) {
    // Same as initSdk but with encrypted token
    initSdk(clientId, encryptedToken, enableLog, withIAP);
}

// ==================== 登录相关 ====================

void TapTap::login(bool useProfile, bool useFriends) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "login", __FILE__, __LINE__);
        return;
    }
    
    const char* scope = useProfile ? "public_profile" : "basic_info";
    
    TapUser_AsyncAuthorize_Result result = TapUser_AsyncAuthorize(scope);
    
    switch (result) {
        case TapUser_AsyncAuthorize_Result::OK:
            Godot::print("Authorization request sent");
            break;
        case TapUser_AsyncAuthorize_Result::Failed:
            emit_signal("onLoginFail", String("Authorization failed"));
            break;
        case TapUser_AsyncAuthorize_Result::InFlight:
            Godot::print("Authorization in flight");
            break;
        default:
            emit_signal("onLoginFail", String("Unknown authorization error"));
            break;
    }
}

bool TapTap::isLogin() {
    if (!is_initialized) return false;
    return true; // 实现需要根据 SDK 提供的接口
}

String TapTap::getUserProfile() {
    if (!is_initialized) {
        return "{}";
    }
    
    // 这需要调用 TapTap SDK 的获取用户信息接口
    // 返回 JSON 格式字符串
    return "{}";
}

void TapTap::logout() {
    if (!is_initialized) return;
    
    Godot::print("User logged out");
}

void TapTap::logoutThenRestart() {
    if (!is_initialized) return;
    
    logout();
    restartApp();
}

// ==================== 合规认证 ====================

void TapTap::compliance() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "compliance", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Starting compliance check");
}

// ==================== 正版验证 ====================

void TapTap::checkLicense(bool forceCheck) {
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

void TapTap::queryDLC(Array skuIds) {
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

void TapTap::purchaseDLC(String skuId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "purchaseDLC", __FILE__, __LINE__);
        return;
    }
    
    TapDLC_ShowStore(skuId.alloc_c_string());
}

// ==================== IAP 内购 ====================

void TapTap::queryProductDetailsAsync(Array products) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "queryProductDetailsAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Querying product details");
}

void TapTap::launchBillingFlow(String productId, String obfuscatedAccountId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "launchBillingFlow", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Launching billing flow");
}

void TapTap::finishPurchaseAsync(String orderId, String purchaseToken) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "finishPurchaseAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Finishing purchase");
}

void TapTap::queryUnfinishedPurchaseAsync() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "queryUnfinishedPurchaseAsync", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Querying unfinished purchases");
}

// ==================== 工具方法 ====================

void TapTap::showTip(String text) {
    std::string tip_text = text.alloc_c_string();
    Godot::print(("Tip: " + tip_text).c_str());
    
    // 在 Windows 上显示 Toast 通知
    // 这可以使用 Windows API 或 Godot 的通知系统
}

void TapTap::restartApp() {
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

void TapTap::createArchive(Dictionary metadata, String archiveFilePath, String archiveCoverPath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "createArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Creating archive");
}

void TapTap::getArchiveList() {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "getArchiveList", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Getting archive list");
}

void TapTap::downloadArchiveData(String archiveUuid, String archiveFileId, String localArchivePath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "downloadArchiveData", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Downloading archive data");
}

void TapTap::updateArchive(String archiveUuid, Dictionary metadata, String archiveFilePath, String archiveCoverPath) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "updateArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Updating archive");
}

void TapTap::deleteArchive(String archiveUuid) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "deleteArchive", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Deleting archive");
}

void TapTap::getArchiveCover(String archiveUuid, String archiveFileId) {
    if (!is_initialized) {
        Godot::print_error("SDK not initialized", "getArchiveCover", __FILE__, __LINE__);
        return;
    }
    
    Godot::print("Getting archive cover");
}
