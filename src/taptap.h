#ifndef TAPTAP_H
#define TAPTAP_H

#include <Godot.hpp>
#include <Node.hpp>
#include <Dictionary.hpp>
#include <String.hpp>
#include <Array.hpp>
#include <Variant.hpp>
#include "../sdk/taptap_api.h"

namespace godot {

class TapTap : public Node {
    GODOT_CLASS(TapTap, Node)

private:
    static TapTap* _singleton;
    bool is_initialized;

    // Callback helpers
    static void OnAuthorizeFinished(TapEventID eventID, void* data);
    static void OnGamePlayableStatusChanged(TapEventID eventID, void* data);
    static void OnDLCPlayableStatusChanged(TapEventID eventID, void* data);
    static void OnCloudSaveCallback(TapEventID eventID, void* data);

public:
    static void _register_methods();

    TapTap();
    ~TapTap();

    void _init();

    // 基础API
    void initSdk(String clientId, String clientToken, bool enableLog = false, bool withIAP = false);
    void initSdkWithEncryptedToken(String clientId, String encryptedToken, bool enableLog = false, bool withIAP = false);
    
    // 登录相关
    void login(bool useProfile = false, bool useFriends = false);
    bool isLogin();
    String getUserProfile();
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
    
    // 云存档
    void createArchive(Dictionary metadata, String archiveFilePath, String archiveCoverPath = "");
    void getArchiveList();
    void downloadArchiveData(String archiveUuid, String archiveFileId, String localArchivePath);
    void updateArchive(String archiveUuid, Dictionary metadata, String archiveFilePath, String archiveCoverPath = "");
    void deleteArchive(String archiveUuid);
    void getArchiveCover(String archiveUuid, String archiveFileId);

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

    static TapTap* get_singleton();
};

}

#endif
