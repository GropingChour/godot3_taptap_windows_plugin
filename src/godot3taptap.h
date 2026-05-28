#ifndef TAPTAP_H
#define TAPTAP_H

#include <Godot.hpp>
#include <Node.hpp>
#include <Dictionary.hpp>
#include <String.hpp>
#include <Array.hpp>
#include <Variant.hpp>
#include <Engine.hpp>
#include <PoolArrays.hpp>
#include <File.hpp>
#include <JSON.hpp>
#include <JSONParseResult.hpp>
#include <Marshalls.hpp>
#include <HTTPRequest.hpp>
#include <HTTPClient.hpp>
#include <Crypto.hpp>
#include "../sdk/taptap_api.h"
#include "../sdk/taptap_cloudsave.h"
#include "../sdk/taptap_achievement.h"

namespace godot {

class ZipArchiver;  // Forward declaration

class Godot3Taptap : public Object {
    GODOT_CLASS(Godot3Taptap, Object)

private:
    static Godot3Taptap* _singleton;
    bool is_initialized;
    
    // MAC Token storage for API requests
    String mac_token_kid;
    String mac_token_mac_key;
    String mac_token_mac_algorithm;
    String mac_token_type;
    String client_id;
    
    // Parent node for creating HTTPRequest
    Node* parent_node;
    HTTPRequest* http_request_profile;
    
    // Cached user profile data
    Dictionary cached_user_profile;
    
    // ZIP archiver instance
    ZipArchiver* zip_archiver;
    
    // ZIP file preservation control
    bool keep_temp_zip_files;
    
    // HTTP response handler
    void _on_profile_request_completed(int result, int response_code, PoolStringArray headers, PoolByteArray body);

    // Callback helpers
    static void OnAuthorizeFinished(TapEventID eventID, void* data);
    static void OnGamePlayableStatusChanged(TapEventID eventID, void* data);
    static void OnDLCPlayableStatusChanged(TapEventID eventID, void* data);
    static void OnCloudSaveCallback(TapEventID eventID, void* data);
    
    // CloudSave callback helpers
    static void OnCloudSaveCreate(TapEventID eventID, void* data);
    static void OnCloudSaveUpdate(TapEventID eventID, void* data);
    static void OnCloudSaveList(TapEventID eventID, void* data);
    static void OnCloudSaveDelete(TapEventID eventID, void* data);
    static void OnCloudSaveGetData(TapEventID eventID, void* data);
    static void OnCloudSaveGetCover(TapEventID eventID, void* data);
    
    // Achievement callback helpers
    static void OnAchievementUnlock(TapEventID eventID, void* data);
    static void OnAchievementIncrement(TapEventID eventID, void* data);
    
    // CloudSave helper methods
    static Dictionary createArchiveDataDict(const TapCloudSaveInfo* info);
    static int64_t next_request_id;
    static Dictionary& getDownloadPathsMap();  // 懒初始化的 Dictionary，避免静态初始化问题
    static Dictionary& getTempFilesMap();  // 用于跟踪需要清理的临时ZIP文件
    
    // Encryption/Decryption helpers
    static String getDecryptKey();
    static String decryptToken(const String& encryptedToken, const String& key);
    
    // Debug print helper - only prints in debug builds
    static void printDebug(const String& message);
    
    // Verbose debug print helper - only in DEBUG mode (compile-time)
    static void printDebugVerbose(const String& message);
    
    // MAC Token helpers
    String generateMacSignature(const String& method, const String& uri, const String& host, int port, const String& nonce, int64_t timestamp);
    
    // Profile cache helpers
    Dictionary loadProfileCache();
    void saveProfileCache(const Dictionary& profile);
    bool isCacheExpired(int64_t timestamp);
    
    // ZIP压缩/解压 helper（用于清理临时文件）
    static bool deleteRecursive(const String& path);

public:
    static void _register_methods();

    Godot3Taptap();
    ~Godot3Taptap();

    void _init();

    // 基础API
    void setParentNode(Node* node);
    bool initSdk(String clientId, String clientToken, bool enableLog = false, bool withIAP = false);
    bool initSdkWithEncryptedToken(String clientId, String encryptedToken, bool enableLog = false, bool withIAP = false);
    
    // 登录相关
    void login(bool useProfile = false, bool useFriends = false);
    bool isLogin();
    void fetchUserProfile();  // 异步获取用户资料
    Dictionary getUserProfile();  // 同步返回缓存的用户资料
    void logout();
    void logoutThenRestart();
    
    // 合规认证
    void compliance();
    
    // 正版验证
    void checkLicense(bool forceCheck = false);
    void queryDLC(Array skuIds);
    void purchaseDLC(String skuId);
    
    // IAP 内购
    void queryProductDetailsAsync(Array products);
    void launchBillingFlow(String productId, String obfuscatedAccountId);
    void finishPurchaseAsync(String orderId, String purchaseToken);
    void queryUnfinishedPurchaseAsync();
    
    // 工具方法
    void showTip(String text);
    void restartApp();
    
    // ZIP文件保留控制
    void setKeepTempZipFiles(bool keep);
    bool isKeepTempZipFiles() const;
    
    // SDK 生命周期管理
    void onUpdate();  // 每帧调用以处理 SDK 回调
    void shutdown();  // 关闭 SDK 并清理资源
    
    // 云存档
    void createArchive(Dictionary metadata, String archiveFilePath, String archiveCoverPath = "");
    void getArchiveList();
    void downloadArchiveData(String archiveUuid, String archiveFileId, String localArchivePath);
    void updateArchive(String archiveUuid, Dictionary metadata, String archiveFilePath, String archiveCoverPath = "");
    void deleteArchive(String archiveUuid);
    void getArchiveCover(String archiveUuid, String archiveFileId);
    
    // 成就系统
    void unlockAchievement(String achievementId);
    void incrementAchievement(String achievementId, int steps);
    void showAchievements();

    // Signals (will be declared in the register_methods)
    // onLoginSuccess
    // onLoginFail
    // onLoginCancel
    // onComplianceResult
    // onLicenseSuccess
    // onLicenseFailed
    // onDLCQueryResult
    // onDLCPurchaseResult
    // onProductDetailsResponse
    // onPurchaseUpdated
    // onFinishPurchaseResponse
    // onQueryUnfinishedPurchaseResponse
    // onLaunchBillingFlowResult
    // onCloudSaveCallback
    // ... and other cloud save signals

    static Godot3Taptap* get_singleton();
};

}

#endif
