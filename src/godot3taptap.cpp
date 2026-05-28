#include "godot3taptap.h"
#include "ZipArchiver.h"
#include "Directory.hpp"
#include "OS.hpp"
#include "ProjectSettings.hpp"
#include "String.hpp"
#include "taptap_api.h"
#include "taptap_cloudsave.h"
#include "taptap_achievement.h"
#include <cstring>
#include <cstdio>  // For sprintf_s
#include <sstream>
#include <windows.h> // For ShellExecuteA, GetModuleFileNameA, etc.


using namespace godot;

// Static instance
Godot3Taptap *Godot3Taptap::_singleton = nullptr;
int64_t Godot3Taptap::next_request_id = 1;



// 懒初始化 Dictionary，避免静态初始化顺序问题
Dictionary &Godot3Taptap::getDownloadPathsMap() {
  static Dictionary instance;
  return instance;
}

Dictionary &Godot3Taptap::getTempFilesMap() {
  static Dictionary instance;
  return instance;
}

void Godot3Taptap::_register_methods() {
  // 基础 API
  register_method("setParentNode", &Godot3Taptap::setParentNode);
  register_method("initSdk", &Godot3Taptap::initSdk);
  register_method("initSdkWithEncryptedToken",
                  &Godot3Taptap::initSdkWithEncryptedToken);

  // 登录相关
  register_method("login", &Godot3Taptap::login);
  register_method("isLogin", &Godot3Taptap::isLogin);
  register_method("fetchUserProfile",
                  &Godot3Taptap::fetchUserProfile); // 异步获取
  register_method("getUserProfile",
                  &Godot3Taptap::getUserProfile); // 同步返回缓存
  register_method("logout", &Godot3Taptap::logout);
  register_method("logoutThenRestart", &Godot3Taptap::logoutThenRestart);

  // 合规认证
  register_method("compliance", &Godot3Taptap::compliance);

  // 正版验证
  register_method("checkLicense", &Godot3Taptap::checkLicense);
  register_method("queryDLC", &Godot3Taptap::queryDLC);
  register_method("purchaseDLC", &Godot3Taptap::purchaseDLC);

  // IAP 内购
  register_method("queryProductDetailsAsync",
                  &Godot3Taptap::queryProductDetailsAsync);
  register_method("launchBillingFlow", &Godot3Taptap::launchBillingFlow);
  register_method("finishPurchaseAsync", &Godot3Taptap::finishPurchaseAsync);
  register_method("queryUnfinishedPurchaseAsync",
                  &Godot3Taptap::queryUnfinishedPurchaseAsync);

  // 工具方法
  register_method("showTip", &Godot3Taptap::showTip);
  register_method("restartApp", &Godot3Taptap::restartApp);
  
  // ZIP文件保留控制
  register_method("setKeepTempZipFiles", &Godot3Taptap::setKeepTempZipFiles);
  register_method("isKeepTempZipFiles", &Godot3Taptap::isKeepTempZipFiles);

  // SDK 生命周期管理
  register_method("onUpdate", &Godot3Taptap::onUpdate);
  register_method("shutdown", &Godot3Taptap::shutdown);

  // HTTP 响应处理
  register_method("_on_profile_request_completed",
                  &Godot3Taptap::_on_profile_request_completed);

  // 云存档
  register_method("createArchive", &Godot3Taptap::createArchive);
  register_method("getArchiveList", &Godot3Taptap::getArchiveList);
  register_method("downloadArchiveData", &Godot3Taptap::downloadArchiveData);
  register_method("updateArchive", &Godot3Taptap::updateArchive);
  register_method("deleteArchive", &Godot3Taptap::deleteArchive);
  register_method("getArchiveCover", &Godot3Taptap::getArchiveCover);

  // 成就系统
  register_method("unlockAchievement", &Godot3Taptap::unlockAchievement);
  register_method("incrementAchievement", &Godot3Taptap::incrementAchievement);
  register_method("showAchievements", &Godot3Taptap::showAchievements);

  // 信号定义
  register_signal<Godot3Taptap>("onInitSuccess");
  register_signal<Godot3Taptap>("onInitFailed", "error_code",
                                GODOT_VARIANT_TYPE_INT, "error_message",
                                GODOT_VARIANT_TYPE_STRING);

  register_signal<Godot3Taptap>("onLoginSuccess");
  register_signal<Godot3Taptap>("onLoginFail", "message",
                                GODOT_VARIANT_TYPE_STRING);
  register_signal<Godot3Taptap>("onLoginCancel");

  register_signal<Godot3Taptap>("onGetUserProfileSuccess", "profile_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onGetUserProfileFailed", "error_message",
                                GODOT_VARIANT_TYPE_STRING);

  register_signal<Godot3Taptap>("onComplianceResult", "code",
                                GODOT_VARIANT_TYPE_INT, "info",
                                GODOT_VARIANT_TYPE_STRING);

  register_signal<Godot3Taptap>("onLicenseSuccess");
  register_signal<Godot3Taptap>("onLicenseFailed");

  register_signal<Godot3Taptap>("onDLCQueryResult", "query_result",
                                GODOT_VARIANT_TYPE_STRING);
  register_signal<Godot3Taptap>("onDLCPurchaseResult", "sku_id",
                                GODOT_VARIANT_TYPE_STRING, "status",
                                GODOT_VARIANT_TYPE_INT);

  register_signal<Godot3Taptap>("onProductDetailsResponse", "response_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onPurchaseUpdated", "purchase_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onFinishPurchaseResponse", "response_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onQueryUnfinishedPurchaseResponse",
                                "response_data", GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onLaunchBillingFlowResult", "result_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);

  register_signal<Godot3Taptap>("onCloudSaveCallback", "result_code",
                                GODOT_VARIANT_TYPE_INT);
  register_signal<Godot3Taptap>("onCreateArchiveSuccess", "archive_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onCreateArchiveFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onGetArchiveListSuccess", "archives",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onGetArchiveListFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onDownloadArchiveDataSuccess", "archive_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onDownloadArchiveDataFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onUpdateArchiveSuccess", "archive_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onUpdateArchiveFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onDeleteArchiveSuccess", "archive_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onDeleteArchiveFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onGetArchiveCoverSuccess", "cover_data",
                                GODOT_VARIANT_TYPE_POOL_BYTE_ARRAY);
  register_signal<Godot3Taptap>("onGetArchiveCoverFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);

  // 成就系统信号
  register_signal<Godot3Taptap>("onAchievementUnlockSuccess", "achievement_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onAchievementUnlockFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onAchievementIncrementSuccess", "achievement_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
  register_signal<Godot3Taptap>("onAchievementIncrementFailed", "error_data",
                                GODOT_VARIANT_TYPE_DICTIONARY);
}

Godot3Taptap::Godot3Taptap()
    : is_initialized(false), parent_node(nullptr),
      http_request_profile(nullptr), zip_archiver(nullptr),
      keep_temp_zip_files(false) {
  if (_singleton == nullptr) {
    _singleton = this;
  }
}

Godot3Taptap::~Godot3Taptap() {
  if (zip_archiver) {
    zip_archiver->free();
    zip_archiver = nullptr;
  }
  
  if (_singleton == this) {
    _singleton = nullptr;
  }
}

void Godot3Taptap::_init() {
  Godot::print("Godot3Taptap singleton initialized");
  
  // Initialize ZIP archiver
  zip_archiver = ZipArchiver::_new();
  zip_archiver->_init();
  // Enable debug logging for ZIP operations
  zip_archiver->setDebugEnabled(true);
}

Godot3Taptap *Godot3Taptap::get_singleton() { return _singleton; }

// Callback implementations
void Godot3Taptap::OnAuthorizeFinished(TapEventID eventID, void *data) {
  Godot::print("OnAuthorizeFinished");
  if (!Godot3Taptap::_singleton || eventID != TapEventID::AuthorizeFinished) {
    return;
  }

  AuthorizeFinishedResponse *response = (AuthorizeFinishedResponse *)data;

  if (response->is_cancel) {
    _singleton->emit_signal("onLoginCancel");
  } else if (response->error[0] != '\0') {
    // 授权失败，显示错误信息
    _singleton->emit_signal("onLoginFail", String(response->error));
  } else {
    // 授权成功，保存 MAC token 信息以便后续 API 调用
    _singleton->mac_token_kid = String(response->kid);
    _singleton->mac_token_mac_key = String(response->mac_key);
    _singleton->mac_token_mac_algorithm = String(response->mac_algorithm);
    _singleton->mac_token_type = String(response->token_type);

    Godot::print("Login successful");
    printDebug(String("Token type: ") + String(response->token_type));
    printDebug(String("Scope: ") + String(response->scope));
    printDebug(String("KID: ") + _singleton->mac_token_kid);
    printDebug(String("MAC algorithm: ") + _singleton->mac_token_mac_algorithm);
    printDebug(String("MAC key length: ") +
               String::num_int64(_singleton->mac_token_mac_key.length()));

    // 打印 MAC key 的前几个字符（不完整显示以保护安全）
    if (_singleton->mac_token_mac_key.length() > 10) {
      printDebug(String("MAC key (first 10 chars): ") +
                 _singleton->mac_token_mac_key.substr(0, 10) + "...");
    }

    _singleton->emit_signal("onLoginSuccess");
  }
}

void Godot3Taptap::OnGamePlayableStatusChanged(TapEventID eventID, void *data) {
  Godot::print("OnGamePlayableStatusChanged");
  if (!Godot3Taptap::_singleton ||
      eventID != TapEventID::GamePlayableStatusChanged) {
    return;
  }

  GamePlayableStatusChangedResponse *response =
      (GamePlayableStatusChangedResponse *)data;

  if (response->is_playable) {
    Godot::print("Game is now playable");
    _singleton->emit_signal("onLicenseSuccess");
  } else {
    Godot::print("Game is not playable (possible refund or block)");
    _singleton->emit_signal("onLicenseFailed");
  }
}

void Godot3Taptap::OnDLCPlayableStatusChanged(TapEventID eventID, void *data) {
  Godot::print("OnDLCPlayableStatusChanged");
  if (!Godot3Taptap::_singleton ||
      eventID != TapEventID::DLCPlayableStatusChanged) {
    return;
  }

  DLCPlayableStatusChangedResponse *response =
      (DLCPlayableStatusChangedResponse *)data;

  String dlc_id = String(response->dlc_id);
  int status = response->is_playable ? 1 : 0;

  Godot::print(
      String("DLC ") + dlc_id +
      (response->is_playable ? " is now playable" : " is now not playable"));
  _singleton->emit_signal("onDLCPurchaseResult", dlc_id, status);
}

void Godot3Taptap::OnCloudSaveCallback(TapEventID eventID, void *data) {
  if (Godot3Taptap::_singleton) {
    _singleton->emit_signal("onCloudSaveCallback", 0);
  }
}

void Godot3Taptap::OnCloudSaveCreate(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveCreate) {
    return;
  }

  TapCloudSaveCreateResponse *response = (TapCloudSaveCreateResponse *)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 创建成功
    result["success"] = true;
    if (response->save) {
      result["archive"] = createArchiveDataDict(response->save);
    }
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onCreateArchiveSuccess", json_str);
  } else {
    // 创建失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onCreateArchiveFailed", json_str);
  }
  
  // 清理临时ZIP文件（无论成功或失败）
  int64_t requestId = response->request_id;
  Dictionary &tempFilesMap = getTempFilesMap();
  if (tempFilesMap.has(requestId)) {
    String tempFilePath = tempFilesMap[requestId];
    
    // 检查是否应该保留临时文件（用于调试）
    if (_singleton->keep_temp_zip_files) {
      printDebug("[Debug] Retaining temp ZIP for debugging: " + tempFilePath);
    } else {
      printDebug("[Cleanup] Deleting temporary file: " + tempFilePath);
      if (deleteRecursive(tempFilePath)) {
        printDebug("[Cleanup] Successfully deleted: " + tempFilePath);
      } else {
        printDebug("[Cleanup] Failed to delete or file already removed: " + tempFilePath);
      }
    }
    tempFilesMap.erase(requestId);
  }
}

void Godot3Taptap::OnCloudSaveUpdate(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveUpdate) {
    return;
  }

  TapCloudSaveUpdateResponse *response = (TapCloudSaveUpdateResponse *)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 更新成功
    result["success"] = true;
    if (response->save) {
      result["archive"] = createArchiveDataDict(response->save);
    }
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onUpdateArchiveSuccess", json_str);
  } else {
    // 更新失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onUpdateArchiveFailed", json_str);
  }
  
  // 清理临时ZIP文件（无论成功或失败）
  int64_t requestId = response->request_id;
  Dictionary &tempFilesMap = getTempFilesMap();
  if (tempFilesMap.has(requestId)) {
    String tempFilePath = tempFilesMap[requestId];
    printDebug("[Cleanup] Deleting temporary file: " + tempFilePath);
    if (deleteRecursive(tempFilePath)) {
      printDebug("[Cleanup] Successfully deleted: " + tempFilePath);
    } else {
      printDebug("[Cleanup] Failed to delete or file already removed: " + tempFilePath);
    }
    tempFilesMap.erase(requestId);
  }
}

void Godot3Taptap::OnCloudSaveList(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveList) {
    return;
  }

  TapCloudSaveListResponse *response = (TapCloudSaveListResponse *)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 获取列表成功
    result["success"] = true;
    result["count"] = response->save_count;

    Array archives;
    for (int32_t i = 0; i < response->save_count; i++) {
      archives.append(createArchiveDataDict(&response->saves[i]));
    }
    result["archives"] = archives;

    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onGetArchiveListSuccess", json_str);
  } else {
    // 获取列表失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onGetArchiveListFailed", json_str);
  }
}

void Godot3Taptap::OnCloudSaveDelete(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveDelete) {
    return;
  }

  TapCloudSaveDeleteResponse *response = (TapCloudSaveDeleteResponse *)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 删除成功
    result["success"] = true;
    result["uuid"] = String(response->uuid);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onDeleteArchiveSuccess", json_str);
  } else {
    // 删除失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onDeleteArchiveFailed", json_str);
  }
}

void Godot3Taptap::OnCloudSaveGetData(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveGetData) {
    return;
  }

  TapCloudSaveGetFileResponse *response = (TapCloudSaveGetFileResponse *)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 获取数据成功
    result["success"] = true;
    result["size"] = response->size;

    // 将数据转换为 PoolByteArray
    PoolByteArray data_array;
    if (response->data && response->size > 0) {
      data_array.resize(response->size);
      PoolByteArray::Write w = data_array.write();
      memcpy(w.ptr(), response->data, response->size);
    }
    result["data"] = data_array;

    // 检查是否需要自动保存和解压
    int64_t requestId = response->request_id;
    Dictionary &pathsMap = _singleton->getDownloadPathsMap();
    if (pathsMap.has(requestId)) {
      String localPath = pathsMap[requestId];
      printDebug("Auto-saving downloaded data to: " + localPath);

      // 检查数据是否是ZIP格式（检查魔数：PK）
      bool isZip = false;
      if (response->size >= 4) {
        const unsigned char *bytes = (const unsigned char *)response->data;
        isZip = (bytes[0] == 0x50 && bytes[1] == 0x4B); // "PK" magic number
      }

      if (isZip) {
        printDebug("Detected ZIP format, extracting...");
        // 解压到目标路径
        if (_singleton && _singleton->zip_archiver && 
            _singleton->zip_archiver->unzipFromBytes(data_array, localPath)) {
          printDebug("Successfully extracted archive to: " + localPath);
          result["extracted"] = true;
          result["extract_path"] = localPath;
        } else {
          printDebug("Failed to extract archive, saving as raw file");
          // 解压失败，保存为原始文件
          File *file = File::_new();
          file->open(localPath + ".zip", File::WRITE);
          file->store_buffer(data_array);
          file->close();
          file->free();
          result["extracted"] = false;
          result["saved_path"] = localPath + ".zip";
        }
      } else {
        // 不是ZIP，直接保存
        printDebug("Not a ZIP file, saving as raw data");
        File *file = File::_new();
        file->open(localPath, File::WRITE);
        file->store_buffer(data_array);
        file->close();
        file->free();
        result["saved_path"] = localPath;
      }

      // 清理映射
      pathsMap.erase(requestId);
    }

    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onDownloadArchiveDataSuccess", json_str);
  } else {
    // 获取数据失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);

    // 清理映射
    int64_t requestId = response->request_id;
    Dictionary &pathsMap = _singleton->getDownloadPathsMap();
    if (pathsMap.has(requestId)) {
      pathsMap.erase(requestId);
    }

    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onDownloadArchiveDataFailed", json_str);
  }
}

void Godot3Taptap::OnCloudSaveGetCover(TapEventID eventID, void *data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::CloudSaveGetCover) {
    return;
  }

  TapCloudSaveGetFileResponse *response = (TapCloudSaveGetFileResponse *)data;

  if (response->error == nullptr) {
    // 获取封面成功 - 直接发送 PoolByteArray（与 Android 端保持一致）
    PoolByteArray cover_array;
    if (response->data && response->size > 0) {
      cover_array.resize(response->size);
      PoolByteArray::Write w = cover_array.write();
      memcpy(w.ptr(), response->data, response->size);
    }
    _singleton->emit_signal("onGetArchiveCoverSuccess", cover_array);
  } else {
    // 获取封面失败
    Dictionary result;
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    // 转换为 JSON 字符串
    JSON *json = JSON::get_singleton();
    String json_str = json->print(result);
    _singleton->emit_signal("onGetArchiveCoverFailed", json_str);
  }
}

Dictionary Godot3Taptap::createArchiveDataDict(const TapCloudSaveInfo *info) {
  Dictionary dict;

  if (info) {
    dict["uuid"] = String(info->uuid);
    dict["fileId"] = String(info->file_id);
    dict["name"] = String(info->name);
    dict["saveSize"] = info->save_size;
    dict["coverSize"] = info->cover_size;
    dict["summary"] = info->summary ? String(info->summary) : String("");
    dict["extra"] = info->extra ? String(info->extra) : String("");
    dict["playtime"] = info->playtime;
    dict["createdTime"] = info->created_time;
    dict["modifiedTime"] = info->modified_time;
  }

  return dict;
}
// ==================== 调试打印工具 ====================

void Godot3Taptap::printDebug(const String &message) {
#if defined(_DEBUG) || defined(DEBUG_ENABLED)
  Godot::print(message);
#endif
}

void Godot3Taptap::printDebugVerbose(const String &message) {
#if defined(_DEBUG) || defined(DEBUG_ENABLED)
  // Verbose logs add a [VERBOSE] prefix to make them easily identifiable
  Godot::print(String("[VERBOSE] ") + message);
#endif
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
      JSON *json = JSON::get_singleton();
      Ref<JSONParseResult> parse_result = json->parse(content);

      if (parse_result->get_error() == Error::OK) {
        Variant result = parse_result->get_result();

        if (result.get_type() == Variant::DICTIONARY) {
          Dictionary config = result;

          if (config.has("encryption_key")) {
            String key = config["encryption_key"];
            if (!key.empty()) {
              // Godot::print(String("Loaded decrypt key from: ") +
              // config_path); Godot::print("key: " + key);
              return key;
            }
          }
        }
      } else {
        Godot::print_error(
            String("Failed to parse JSON at line ") +
                String::num_int64(parse_result->get_error_line()) + ": " +
                parse_result->get_error_string(),
            "getDecryptKey", __FILE__, __LINE__);
      }
    }
  }

  // Fallback: use default key
  printDebug(String("Using default decrypt key (config not found: ") +
             config_path + ")");
  return String("TapTapz9mdoNZSItSxJOvG");
}

String Godot3Taptap::decryptToken(const String &encryptedToken,
                                  const String &key) {
  if (encryptedToken.empty() || key.empty()) {
    return String("");
  }

  // Base64 decode
  Marshalls *marshalls = Marshalls::get_singleton();
  PoolByteArray encrypted_bytes = marshalls->base64_to_raw(encryptedToken);

  if (encrypted_bytes.size() == 0) {
    Godot::print_error("Failed to decode base64 string", "decryptToken",
                       __FILE__, __LINE__);
    return String("");
  }

  // XOR decrypt
  CharString key_cs = key.utf8();
  const char *key_data = key_cs.get_data();
  int key_len = key_cs.length();

  PoolByteArray decrypted;
  decrypted.resize(encrypted_bytes.size());

  PoolByteArray::Read encrypted_read = encrypted_bytes.read();
  PoolByteArray::Write decrypted_write = decrypted.write();

  for (int i = 0; i < encrypted_bytes.size(); i++) {
    decrypted_write[i] = encrypted_read[i] ^ key_data[i % key_len];
  }

  // Convert decrypted bytes to String using godot_string API
  // This properly handles UTF-8 encoding with specified length
  PoolByteArray::Read read = decrypted.read();

  godot_string gd_str;
  godot::api->godot_string_new(&gd_str);
  godot::api->godot_string_parse_utf8_with_len(
      &gd_str, (const char *)read.ptr(), decrypted.size());

  String result = *(String *)&gd_str;
  godot::api->godot_string_destroy(&gd_str);

  return result;
}
// ==================== 基础 API ====================

void Godot3Taptap::setParentNode(Node *node) {
  parent_node = node;
  Godot::print("Parent node set for TapTap singleton");
}

// 实际上这里传入的是Client Public Key
bool Godot3Taptap::initSdk(String clientId, String clientToken, bool enableLog,
                           bool withIAP) {
  if (is_initialized) {
    Godot::print("SDK already initialized");
    return false;
  }

  // Store client ID for later API calls
  this->client_id = clientId;

  ErrMsg errMsg = {0};

  // Check if restart is needed
  if (TapSDK_RestartAppIfNecessary(clientId.alloc_c_string())) {
    Godot::print("Game needs to restart. TapTap will relaunch the game.");
    emit_signal("onInitFailed", (int)TapSDK_Init_Result::FailedGeneric,
                "Game needs to restart. TapTap will relaunch the game.");
    return false;
  }

  // Godot::print("clientToken: " + clientToken);

  // // 打印 alloc_c_string() 的十六进制
  // {
  //   const char *data = clientToken.alloc_c_string();
  //   String hex_str = "alloc_c_string() hex: ";
  //   for (int i = 0; i < strlen(data) && i < 100; i++) {
  //     char hex_buf[4];
  //     sprintf(hex_buf, "%02X ", (unsigned char)data[i]);
  //     hex_str += String(hex_buf);
  //   }
  //   Godot::print(hex_str);
  // }

  // // 打印 pubKey 的十六进制
  // {
  //   String hex_str = "pubKey hex: ";
  //   for (int i = 0; i < strlen(pubKey) && i < 100; i++) {
  //     char hex_buf[4];
  //     sprintf(hex_buf, "%02X ", (unsigned char)pubKey[i]);
  //     hex_str += String(hex_buf);
  //   }
  //   Godot::print(hex_str);
  // }
  // Godot::print(clientToken);

  //   std::cout << "clientToken: " << clientToken.utf8().get_data() <<
  //   std::endl;
  // Initialize SDK
  TapSDK_Init_Result result =
      TapSDK_Init(&errMsg, clientToken.alloc_c_string());
  String strErrMsg = String(errMsg);
  switch (result) {
  case TapSDK_Init_Result::OK:
    is_initialized = true;
    Godot::print("SDK initialized successfully");

    // Register callbacks
    TapSDK_RegisterCallback(TapEventID::AuthorizeFinished, OnAuthorizeFinished);
    TapSDK_RegisterCallback(TapEventID::GamePlayableStatusChanged,
                            OnGamePlayableStatusChanged);
    TapSDK_RegisterCallback(TapEventID::DLCPlayableStatusChanged,
                            OnDLCPlayableStatusChanged);

    // Register CloudSave callbacks
    TapSDK_RegisterCallback(TapEventID::CloudSaveCreate, OnCloudSaveCreate);
    TapSDK_RegisterCallback(TapEventID::CloudSaveUpdate, OnCloudSaveUpdate);
    TapSDK_RegisterCallback(TapEventID::CloudSaveList, OnCloudSaveList);
    TapSDK_RegisterCallback(TapEventID::CloudSaveDelete, OnCloudSaveDelete);
    TapSDK_RegisterCallback(TapEventID::CloudSaveGetData, OnCloudSaveGetData);
    TapSDK_RegisterCallback(TapEventID::CloudSaveGetCover, OnCloudSaveGetCover);

    // Register Achievement callbacks
    TapSDK_RegisterCallback(TapEventID::AchievementUnlock, OnAchievementUnlock);
    TapSDK_RegisterCallback(TapEventID::AchievementIncrement, OnAchievementIncrement);

    // Emit success signal
    emit_signal("onInitSuccess");
    break;
  default:
    Godot::print_error("SDK initialization failed: " + strErrMsg, "initSdk",
                       __FILE__, __LINE__);
    emit_signal("onInitFailed", (int)result, strErrMsg);
    break;
  }

  return true;
}

bool Godot3Taptap::initSdkWithEncryptedToken(String clientId,
                                             String encryptedToken,
                                             bool enableLog, bool withIAP) {
  // Load decryption key and decrypt token
  String key = getDecryptKey();
  if (key.empty()) {
    Godot::print_error("Failed to load decrypt key",
                       "initSdkWithEncryptedToken", __FILE__, __LINE__);
    return false;
  }

  String decrypted = decryptToken(encryptedToken, key);

  if (decrypted.empty()) {
    Godot::print_error("Failed to decrypt token", "initSdkWithEncryptedToken",
                       __FILE__, __LINE__);
    return false;
  }

  // Use decrypted token to initialize SDK
  return initSdk(clientId, decrypted, enableLog, withIAP);
}

// ==================== MAC Token 工具方法 ====================

String Godot3Taptap::generateMacSignature(const String &method,
                                          const String &uri, const String &host,
                                          int port, const String &nonce,
                                          int64_t timestamp) {
  // 调试：打印函数接收到的参数
  printDebug("=== generateMacSignature received parameters ===");
  printDebug("method: " + method);
  printDebug("uri: " + uri);
  printDebug("host: " + host);
  printDebug("port: " + String::num_int64(port));
  printDebug("nonce: " + nonce);
  printDebug("timestamp: " + String::num_int64(timestamp));
  printDebug("mac_key length: " +
             String::num_int64(mac_token_mac_key.length()));
  printDebug("================================================");

  // 构建 MAC 签名的基础字符串
  // Format: ts\nnonce\nmethod\nuri\nhost\nport\n\n
  // 注意：最后是两个换行符（相当于有一个空行）

  // 使用 CharString 确保正确的 UTF-8 编码，并立即转换为 std::string
  // 以避免生命周期问题
  std::string method_str = method.utf8().get_data();
  std::string uri_str = uri.utf8().get_data();
  std::string host_str = host.utf8().get_data();
  std::string nonce_str = nonce.utf8().get_data();

  std::stringstream ss;
  ss << timestamp << "\n"
     << nonce_str << "\n"
     << method_str << "\n"
     << uri_str << "\n"
     << host_str << "\n"
     << port << "\n\n"; // 最后两个换行符很重要！

  std::string normalized_request = ss.str();

  // 调试：打印签名输入
  printDebug("Normalized request string length: " +
             String::num_int64(normalized_request.length()));
  String hex_str = "Normalized request (hex): ";
  for (size_t i = 0; i < normalized_request.length() && i < 200; i++) {
    char buf[4];
    sprintf(buf, "%02X ", (unsigned char)normalized_request[i]);
    hex_str += String(buf);
  }
  printDebug(hex_str);
  printDebug("Normalized request string:");
  printDebug(String(normalized_request.c_str()));

  // 使用 Godot Crypto 类的 HMAC-SHA1
  Crypto *crypto = Crypto::_new();

  // 准备 key - 使用 CharString 确保正确编码
  CharString mac_key_cs = mac_token_mac_key.utf8();
  PoolByteArray key_bytes;
  key_bytes.resize(mac_key_cs.length());
  {
    PoolByteArray::Write w = key_bytes.write();
    memcpy(w.ptr(), mac_key_cs.get_data(), mac_key_cs.length());
  }

  // 打印 key 的十六进制
  String key_hex = "MAC key (hex): ";
  PoolByteArray::Read key_read = key_bytes.read();
  for (int i = 0; i < key_bytes.size() && i < 100; i++) {
    char buf[4];
    sprintf(buf, "%02X ", (unsigned char)key_read[i]);
    key_hex += String(buf);
  }
  printDebug(key_hex);

  // 准备 message
  PoolByteArray msg_bytes;
  msg_bytes.resize(normalized_request.length());
  {
    PoolByteArray::Write w = msg_bytes.write();
    memcpy(w.ptr(), normalized_request.c_str(), normalized_request.length());
  }

  // 调用 hmac_digest，hash_type: 1 = SHA1
  PoolByteArray hash_bytes = crypto->hmac_digest(1, key_bytes, msg_bytes);

  // Base64 编码
  Marshalls *marshalls = Marshalls::get_singleton();
  String result = marshalls->raw_to_base64(hash_bytes);

  crypto->free();

  return result;
}

// ==================== 登录相关 ====================

void Godot3Taptap::login(bool useProfile, bool useFriends) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized. Please call initSdk first.",
                       "login", __FILE__, __LINE__);
    emit_signal("onLoginFail", String("SDK not initialized"));
    return;
  }

  const char *scope = useProfile ? "public_profile" : "basic_info";

  TapUser_AsyncAuthorize_Result result = TapUser_AsyncAuthorize(scope);

  switch (result) {
  case TapUser_AsyncAuthorize_Result::OK:
    Godot::print(
        "Authorization request sent, waiting for user confirmation...");
    break;

  case TapUser_AsyncAuthorize_Result::Failed:
    Godot::print_error("Failed to initiate authorization. Please retry.",
                       "login", __FILE__, __LINE__);
    emit_signal(
        "onLoginFail",
        String("Failed to initiate authorization. Possible network issue."));
    break;

  case TapUser_AsyncAuthorize_Result::InFlight:
    Godot::print("Authorization already in progress, please wait...");
    break;

  case TapUser_AsyncAuthorize_Result::Unknown:
  default:
    Godot::print_error(
        "Authorization failed. Please check SDK initialization status.",
        "login", __FILE__, __LINE__);
    emit_signal(
        "onLoginFail",
        String("Authorization failed. SDK may not be properly initialized."));
    break;
  }
}

bool Godot3Taptap::isLogin() {
  if (!is_initialized)
    return false;

  // 尝试获取 OpenID，如果能获取到说明用户已登录
  char buffer[256] = {0};
  return TapUser_GetOpenID(buffer);
}

void Godot3Taptap::fetchUserProfile() {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "fetchUserProfile", __FILE__,
                       __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "SDK not initialized";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "SDK not initialized");
    return;
  }

  if (mac_token_kid.empty() || mac_token_mac_key.empty()) {
    Godot::print_error("User not logged in or MAC token not available",
                       "fetchUserProfile", __FILE__, __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "User not logged in";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "User not logged in");
    return;
  }

  if (!parent_node) {
    Godot::print_error("Parent node not set. Call setParentNode() first",
                       "fetchUserProfile", __FILE__, __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "Parent node not set";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "Parent node not set");
    return;
  }

  // ==================== 缓存检查 ====================
  // 尝试加载缓存
  Dictionary cached = loadProfileCache();
  bool has_cache = !cached.empty() && cached.has("cache_timestamp");
  bool cache_valid = false;

  if (has_cache) {
    int64_t cache_timestamp = cached["cache_timestamp"];
    cache_valid = !isCacheExpired(cache_timestamp);

    if (cache_valid) {
      // 缓存有效，立即返回缓存数据
      printDebug("[Profile Cache] Using valid cache, emitting success");
      cached_user_profile = cached;
      emit_signal("onGetUserProfileSuccess", cached);
      // 不发起新的请求，直接返回
      return;
    } else {
      // 缓存过期，先返回旧缓存（如果有），然后尝试更新
      printDebug("[Profile Cache] Cache expired, returning old data and "
                 "attempting update");
      cached_user_profile = cached;
      emit_signal("onGetUserProfileSuccess", cached);
      // 继续执行下面的代码以更新缓存
    }
  } else {
    printDebug("[Profile Cache] No cache found, fetching from API");
  }

  // ==================== 发起 API 请求 ====================

  // 构建请求参数
  String url =
      "https://open.tapapis.cn/account/profile/v1?client_id=" + client_id;
  String uri = "/account/profile/v1?client_id=" + client_id;

  // 生成 nonce 和 timestamp
  // 使用 get_unix_time() 获取 UTC 时间戳（Godot 默认返回 UTC 时间）
  uint64_t timestamp = OS::get_singleton()->get_unix_time();

  // 打印时间信息以供调试
  Dictionary time_dict = OS::get_singleton()->get_datetime(true); // true = UTC
  printDebug("Current UTC timestamp: " + String::num_int64(timestamp));
  printDebug("Current UTC time: " + String::num_int64(time_dict["year"]) + "-" +
             String::num_int64(time_dict["month"]) + "-" +
             String::num_int64(time_dict["day"]) + " " +
             String::num_int64(time_dict["hour"]) + ":" +
             String::num_int64(time_dict["minute"]) + ":" +
             String::num_int64(time_dict["second"]));

  String nonce = String::num_int64(timestamp) + "_" +
                 String::num(OS::get_singleton()->get_ticks_msec());

  // 生成 MAC 签名
  String mac_signature = generateMacSignature("GET", uri, "open.tapapis.cn",
                                              443, nonce, timestamp);

  printDebug("Generated MAC signature: " + mac_signature);

  if (mac_signature.empty()) {
    Godot::print_error("Failed to generate MAC signature", "fetchUserProfile",
                       __FILE__, __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "Failed to generate MAC signature";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "Failed to generate MAC signature");
    return;
  }

  // 构建 Authorization header
  // HTTPRequest expects "Header-Name: value" format
  String auth_value = String("MAC id=\"") + mac_token_kid + "\",ts=\"" +
                      String::num_int64(timestamp) + "\",nonce=\"" + nonce +
                      "\",mac=\"" + mac_signature + "\"";

  String auth_header = "Authorization: " + auth_value;

  printDebug("Authorization header: " + auth_header);

  // 创建 HTTPRequest 节点
  http_request_profile = HTTPRequest::_new();
  parent_node->add_child(http_request_profile);

  // 连接 request_completed 信号
  http_request_profile->connect("request_completed", this,
                                "_on_profile_request_completed");

  // 构建请求头
  PoolStringArray headers;
  headers.append(auth_header);

  // 发起请求
  Error err =
      http_request_profile->request(url, headers, true, HTTPClient::METHOD_GET);

  if (err != Error::OK) {
    http_request_profile->queue_free();
    http_request_profile = nullptr;
    Godot::print_error("HTTP request failed: " +
                           String::num_int64((int64_t)err),
                       "fetchUserProfile", __FILE__, __LINE__);
    emit_signal("onGetUserProfileFailed", "HTTP request failed");
    return;
  }

  Godot::print("User profile request sent");
}

void Godot3Taptap::logout() {
  if (!is_initialized)
    return;

  // 清空缓存
  cached_user_profile.clear();

  Godot::print("User logged out");
}

void Godot3Taptap::_on_profile_request_completed(int result, int response_code,
                                                 PoolStringArray headers,
                                                 PoolByteArray body) {
  // 清理 HTTPRequest
  if (http_request_profile) {
    http_request_profile->queue_free();
    http_request_profile = nullptr;
  }

  if (result != HTTPRequest::RESULT_SUCCESS) {
    String error_msg =
        "HTTP request failed with result: " + String::num_int64(result);
    Godot::print_error(error_msg, "_on_profile_request_completed", __FILE__,
                       __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = error_msg;
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", error_msg);
    return;
  }

  // 解析响应体（无论状态码如何）
  PoolByteArray::Read r = body.read();

  godot_string gd_str_temp;
  godot::api->godot_string_new(&gd_str_temp);
  godot::api->godot_string_parse_utf8_with_len(
      &gd_str_temp, (const char *)r.ptr(), body.size());
  String response_text_temp = *(String *)&gd_str_temp;
  godot::api->godot_string_destroy(&gd_str_temp);

  if (response_code != 200) {
    String error_msg =
        "HTTP response code: " + String::num_int64(response_code) +
        ", body: " + response_text_temp;
    Godot::print_error(error_msg, "_on_profile_request_completed", __FILE__,
                       __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = error_msg;
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", error_msg);
    return;
  }

  // 使用已解析的响应文本
  // 使用已解析的响应文本
  JSON *json = JSON::get_singleton();
  Ref<JSONParseResult> parse_result = json->parse(response_text_temp);

  if (parse_result->get_error() != Error::OK) {
    String error_msg =
        "Failed to parse JSON: " + parse_result->get_error_string();
    Godot::print_error(error_msg, "_on_profile_request_completed", __FILE__,
                       __LINE__);
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = error_msg;
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", error_msg);
    return;
  }

  Variant result_data = parse_result->get_result();
  if (result_data.get_type() != Variant::DICTIONARY) {
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "Response is not a dictionary";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "Response is not a dictionary");
    return;
  }

  Dictionary response = result_data;

  // TapTap API 返回格式: { "data": {...}, "success": true, "now": timestamp }
  // GDScript 层期望直接访问 profile.name，所以提取 data 节点
  if (!response.has("data")) {
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "Response missing 'data' field";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed", "Response missing 'data' field");
    return;
  }

  Variant data_variant = response["data"];
  if (data_variant.get_type() != Variant::DICTIONARY) {
    // 即使失败也尝试返回 open_id
    Dictionary error_data;
    error_data["error"] = "Response 'data' is not a dictionary";
    char openid_buffer[256] = {0};
    if (TapUser_GetOpenID(openid_buffer)) {
      error_data["openId"] = String(openid_buffer);
    }
    cached_user_profile = error_data;
    emit_signal("onGetUserProfileFailed",
                "Response 'data' is not a dictionary");
    return;
  }

  Dictionary profile = data_variant;

  // API 响应中没有 openId，需要从 SDK 获取并添加到 profile 中
  char openid_buffer[256] = {0};
  if (TapUser_GetOpenID(openid_buffer)) {
    profile["openId"] = String(openid_buffer);
  }

  // 保存到缓存（内存）
  cached_user_profile = profile;

  // 保存到磁盘缓存
  saveProfileCache(profile);

  emit_signal("onGetUserProfileSuccess", profile);
}

Dictionary Godot3Taptap::getUserProfile() {
  // 同步返回缓存的用户资料
  return cached_user_profile;
}

// ==================== Profile Cache Helpers ====================

Dictionary Godot3Taptap::loadProfileCache() {
  Dictionary result;

  // 使用 user:// 路径
  String cache_path = "user://taptap_profile_cache.json";
  String global_cache_path =
      ProjectSettings::get_singleton()->globalize_path(cache_path);

  printDebug("[Profile Cache] Loading cache from: " + global_cache_path);

  File *file = File::_new();
  if (!file->file_exists(cache_path)) {
    printDebug("[Profile Cache] Cache file does not exist");
    file->free();
    return result;
  }

  Error err = file->open(cache_path, File::READ);
  if (err != Error::OK) {
    Godot::print_error("Failed to open cache file: " +
                           String::num_int64((int64_t)err),
                       "loadProfileCache", __FILE__, __LINE__);
    file->free();
    return result;
  }

  String json_text = file->get_as_text();
  file->close();
  file->free();

  if (json_text.empty()) {
    printDebug("[Profile Cache] Cache file is empty");
    return result;
  }

  // 解析 JSON
  JSON *json = JSON::get_singleton();
  Ref<JSONParseResult> parse_result = json->parse(json_text);

  if (parse_result->get_error() != Error::OK) {
    Godot::print_error("Failed to parse cache JSON: " +
                           parse_result->get_error_string(),
                       "loadProfileCache", __FILE__, __LINE__);
    return result;
  }

  Variant data = parse_result->get_result();
  if (data.get_type() != Variant::DICTIONARY) {
    Godot::print_error("Cache data is not a dictionary", "loadProfileCache",
                       __FILE__, __LINE__);
    return result;
  }

  result = data;
  printDebug("[Profile Cache] Successfully loaded cache with " +
             String::num_int64(result.size()) + " fields");

  return result;
}

void Godot3Taptap::saveProfileCache(const Dictionary &profile) {
  if (profile.empty()) {
    printDebug("[Profile Cache] Profile is empty, skipping save");
    return;
  }

  // 创建缓存数据，包含时间戳
  Dictionary cache_data;
  Array keys = profile.keys();
  for (int i = 0; i < keys.size(); i++) {
    cache_data[keys[i]] = profile[keys[i]];
  }

  // 添加当前时间戳（秒）
  int64_t current_time = OS::get_singleton()->get_unix_time();
  cache_data["cache_timestamp"] = current_time;

  // 转换为 JSON
  JSON *json = JSON::get_singleton();
  String json_text = json->print(cache_data);

  // 使用 user:// 路径
  String cache_path = "user://taptap_profile_cache.json";
  String global_cache_path =
      ProjectSettings::get_singleton()->globalize_path(cache_path);

  printDebug("[Profile Cache] Saving cache to: " + global_cache_path);

  File *file = File::_new();
  Error err = file->open(cache_path, File::WRITE);
  if (err != Error::OK) {
    Godot::print_error("Failed to open cache file for writing: " +
                           String::num_int64((int64_t)err),
                       "saveProfileCache", __FILE__, __LINE__);
    file->free();
    return;
  }

  file->store_string(json_text);
  file->close();
  file->free();

  printDebug("[Profile Cache] Successfully saved cache at timestamp: " +
             String::num_int64(current_time));
}

bool Godot3Taptap::isCacheExpired(int64_t cache_timestamp) {
  // 缓存过期时间：24小时 = 86400秒
  const int64_t CACHE_EXPIRATION_SECONDS = 86400;

  int64_t current_time = OS::get_singleton()->get_unix_time();
  int64_t elapsed = current_time - cache_timestamp;

  bool expired = elapsed >= CACHE_EXPIRATION_SECONDS;
  printDebug("[Profile Cache] Cache age: " + String::num_int64(elapsed) +
             "s, expired: " + (expired ? "true" : "false"));

  return expired;
}

void Godot3Taptap::logoutThenRestart() {
  if (!is_initialized)
    return;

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
  emit_signal("onComplianceResult", 500, "skip compliance in windows");
}

// ==================== 正版验证 ====================

void Godot3Taptap::checkLicense(bool forceCheck) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "checkLicense", __FILE__,
                       __LINE__);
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
  query_result["resultCode"] = 0;
  query_result["codeName"] = "QUERY_RESULT_OK";

  Dictionary queryList;
  for (int i = 0; i < skuIds.size(); i++) {
    String skuId = skuIds[i];
    queryList[skuId] = TapDLC_IsOwned(skuId.alloc_c_string()) ? 1 : 0;
  }

  query_result["resultList"] = queryList;

  // 转换为 JSON 字符串
  JSON *json = JSON::get_singleton();
  String json_string = json->print(query_result);

  emit_signal("onDLCQueryResult", json_string);
}

void Godot3Taptap::purchaseDLC(String skuId) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "purchaseDLC", __FILE__,
                       __LINE__);
    return;
  }

  TapDLC_ShowStore(skuId.alloc_c_string());
}

// ==================== IAP 内购 ====================

void Godot3Taptap::queryProductDetailsAsync(Array products) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "queryProductDetailsAsync",
                       __FILE__, __LINE__);
    return;
  }

  Godot::print("Querying product details");
}

void Godot3Taptap::launchBillingFlow(String productId,
                                     String obfuscatedAccountId) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "launchBillingFlow", __FILE__,
                       __LINE__);
    return;
  }

  Godot::print("Launching billing flow");
}

void Godot3Taptap::finishPurchaseAsync(String orderId, String purchaseToken) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "finishPurchaseAsync", __FILE__,
                       __LINE__);
    return;
  }

  Godot::print("Finishing purchase");
}

void Godot3Taptap::queryUnfinishedPurchaseAsync() {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "queryUnfinishedPurchaseAsync",
                       __FILE__, __LINE__);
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

void Godot3Taptap::setKeepTempZipFiles(bool keep) {
  keep_temp_zip_files = keep;
  printDebug(String("[TapTap] Keep temp ZIP files: ") + (keep ? "enabled" : "disabled"));
}

bool Godot3Taptap::isKeepTempZipFiles() const {
  return keep_temp_zip_files;
}

// ==================== 云存档 ====================

void Godot3Taptap::createArchive(Dictionary metadata, String archiveFilePath,
                                 String archiveCoverPath) {
  // ===== 打印传入参数 =====
  printDebugVerbose("========================================");
  printDebugVerbose("[createArchive] Method called with parameters:");
  printDebugVerbose("  archiveFilePath: " + archiveFilePath);
  printDebugVerbose("  archiveCoverPath: " + archiveCoverPath);
  printDebugVerbose("  metadata keys: " + String::num_int64(metadata.size()));

  // 打印 metadata 内容
  Array keys = metadata.keys();
  for (int i = 0; i < keys.size(); i++) {
    String key = keys[i];
    Variant value = metadata[key];
    String valueStr;
    switch (value.get_type()) {
    case Variant::STRING:
      valueStr = "\"" + value.operator String() + "\"";
      break;
    case Variant::INT:
      valueStr = String::num_int64(value.operator int64_t());
      break;
    case Variant::REAL:
      valueStr = String::num_real(value.operator real_t());
      break;
    case Variant::BOOL:
      valueStr = value.operator bool() ? "true" : "false";
      break;
    case Variant::NIL:
      valueStr = "null";
      break;
    default:
      valueStr = "<complex type>";
    }
    printDebugVerbose("  metadata[\"" + key + "\"] = " + valueStr);
  }
  printDebugVerbose("========================================");
  // ===== 参数日志结束 =====

  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "createArchive", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    return;
  }

  // 检查archiveFilePath是目录还是文件
  Directory *dir = Directory::_new();
  File *file = File::_new();

  // 将 Godot 路径（user://）转换为系统全局路径
  String globalArchivePath = archiveFilePath;
  if (archiveFilePath.begins_with("user://") ||
      archiveFilePath.begins_with("res://")) {
    globalArchivePath =
        ProjectSettings::get_singleton()->globalize_path(archiveFilePath);
    printDebug("[Path-createArchive] Converted Godot path to global path:");
    printDebug("[Path-createArchive]   Original: " + archiveFilePath);
    printDebug("[Path-createArchive]   Global: " + globalArchivePath);
  }

  String actualFilePath = globalArchivePath;
  String tempZipPath;
  bool needsCleanup = false;

  if (dir->dir_exists(globalArchivePath)) {
    // 是目录，需要先压缩
    // 去除路径末尾的斜杠，避免双斜杠问题
    String cleanPath = globalArchivePath;
    while (cleanPath.ends_with("/") || cleanPath.ends_with("\\")) {
      cleanPath = cleanPath.substr(0, cleanPath.length() - 1);
    }
    // 清理路径中的特殊字符 [ ] 以避免Windows文件系统问题
    cleanPath = cleanPath.replace("[", "_").replace("]", "_");
    tempZipPath = cleanPath + ".cloudsave.zip";
    printDebug("Detected directory, compressing to: " + tempZipPath);

    // 关键修复：在printDebug之后重新创建String，避免Godot::print破坏CharString缓存
    String safeArchivePath(globalArchivePath.utf8().get_data());
    String safeTempZipPath(tempZipPath.utf8().get_data());
    
    if (!zip_archiver || !zip_archiver->zipDirectory(safeArchivePath, safeTempZipPath)) {
      Godot::print_error("Failed to compress directory to ZIP", "createArchive",
                         __FILE__, __LINE__);
      Dictionary error;
      error["code"] = -1;
      error["message"] = String("Failed to compress directory");
      JSON *json = JSON::get_singleton();
      String json_str = json->print(error);
      emit_signal("onCreateArchiveFailed", json_str);
      dir->free();
      file->free();
      return;
    }

    actualFilePath = tempZipPath;
    needsCleanup = true;
  } else if (!file->file_exists(globalArchivePath)) {
    Godot::print_error("Archive file or directory does not exist: " +
                           globalArchivePath,
                       "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("Archive file or directory does not exist");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    dir->free();
    file->free();
    return;
  }

  dir->free();
  file->free();

  // 构建请求
  TapCloudSaveCreateRequest request = {0};

  // 提取metadata中的字段
  String name =
      metadata.has("name") ? metadata["name"].operator String() : String("");
  String summary = metadata.has("summary")
                       ? metadata["summary"].operator String()
                       : String("");
  String extra =
      metadata.has("extra") ? metadata["extra"].operator String() : String("");
  int playtime =
      metadata.has("playtime") ? metadata["playtime"].operator int() : 0;

  // 为空值提供默认值
  if (summary.empty()) {
    summary = "Cloud Save";
    printDebug("[Metadata] summary is empty, using default: \"Cloud Save\"");
  }

  // ===== Metadata 验证 =====
  printDebug("[Metadata Validation] Starting validation...");
  printDebug("[Metadata Validation]   name: " + name);
  printDebug("[Metadata Validation]   summary: " + summary);
  printDebug("[Metadata Validation]   extra: " + extra);
  printDebug("[Metadata Validation]   playtime: " +
             String::num_int64(playtime));

  // 验证 name：不允许空，不允许汉字，60字节以内
  if (name.empty()) {
    Godot::print_error("Metadata validation failed: 'name' cannot be empty",
                       "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'name' is required and cannot be empty");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  CharString nameUtf8 = name.utf8();
  int nameByteLen = nameUtf8.length();
  printDebug("[Metadata Validation]   name byte length: " +
             String::num_int64(nameByteLen));

  if (nameByteLen > 60) {
    Godot::print_error(
        "Metadata validation failed: 'name' exceeds 60 bytes (current: " +
            String::num_int64(nameByteLen) + " bytes)",
        "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'name' must be 60 bytes or less (UTF-8)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 检查 name 是否包含汉字（中文字符）
  bool hasChineseChar = false;
  for (int i = 0; i < name.length(); i++) {
    wchar_t c = name[i];
    // CJK Unified Ideographs: U+4E00 to U+9FFF
    // CJK Extension A: U+3400 to U+4DBF
    if ((c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF)) {
      hasChineseChar = true;
      break;
    }
  }

  if (hasChineseChar) {
    Godot::print_error(
        "Metadata validation failed: 'name' cannot contain Chinese characters",
        "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String(
        "Invalid metadata: 'name' must not contain Chinese characters (汉字)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 验证 summary：500字节以内
  CharString summaryUtf8 = summary.utf8();
  int summaryByteLen = summaryUtf8.length();
  printDebug("[Metadata Validation]   summary byte length: " +
             String::num_int64(summaryByteLen));

  if (summaryByteLen > 500) {
    Godot::print_error(
        "Metadata validation failed: 'summary' exceeds 500 bytes (current: " +
            String::num_int64(summaryByteLen) + " bytes)",
        "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'summary' must be 500 bytes or less (UTF-8)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 验证 extra：允许空，1000字节以内
  if (!extra.empty()) {
    CharString extraUtf8 = extra.utf8();
    int extraByteLen = extraUtf8.length();
    printDebug("[Metadata Validation]   extra byte length: " +
               String::num_int64(extraByteLen));

    if (extraByteLen > 1000) {
      Godot::print_error(
          "Metadata validation failed: 'extra' exceeds 1000 bytes (current: " +
              String::num_int64(extraByteLen) + " bytes)",
          "createArchive", __FILE__, __LINE__);
      Dictionary error;
      error["code"] = -1;
      error["message"] = String(
          "Invalid metadata: 'extra' must be 1000 bytes or less (UTF-8)");
      JSON *json = JSON::get_singleton();
      String json_str = json->print(error);
      emit_signal("onCreateArchiveFailed", json_str);
      if (needsCleanup && !tempZipPath.empty()) {
        deleteRecursive(tempZipPath);
      }
      return;
    }
  }

  printDebug("[Metadata Validation] All validations passed");
  // ===== Metadata 验证结束 =====

  // 设置请求参数 - 使用alloc_c_string()确保字符串生命周期正确
  request.name = name.alloc_c_string();
  request.summary = summary.alloc_c_string();
  request.extra = extra.empty() ? nullptr : extra.alloc_c_string();
  request.playtime = playtime;
  request.data_file_path = actualFilePath.alloc_c_string();
  request.cover_file_path =
      archiveCoverPath.empty() ? nullptr : archiveCoverPath.alloc_c_string();

  // 发起异步请求
  int64_t currentRequestId = next_request_id++;
  TapCloudSave_Result result =
      TapCloudSave_AsyncCreate(TapCloudSave(), currentRequestId, &request);

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to create archive, error code: ") +
                           String::num_int64(result),
                       "createArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to create archive");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onCreateArchiveFailed", json_str);

    // 清理临时ZIP文件
    if (needsCleanup && !tempZipPath.empty()) {
      if (keep_temp_zip_files) {
        printDebug("[Debug] Retaining temp ZIP for debugging: " + tempZipPath);
      } else {
        deleteRecursive(tempZipPath);
      }
    }
  } else {
    printDebug("Create archive request sent successfully");
    // 保存临时文件路径，以便在回调中清理
    if (needsCleanup && !tempZipPath.empty()) {
      getTempFilesMap()[currentRequestId] = tempZipPath;
      printDebug("[Cleanup] Registered temporary file for cleanup: " + tempZipPath +
                 " (request_id: " + String::num_int64(currentRequestId) + ")");
    }
  }
}

void Godot3Taptap::getArchiveList() {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "getArchiveList", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onGetArchiveListFailed", json_str);
    return;
  }

  // 发起异步请求
  TapCloudSave_Result result =
      TapCloudSave_AsyncList(TapCloudSave(), next_request_id++);

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to get archive list, error code: ") +
                           String::num_int64(result),
                       "getArchiveList", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to get archive list");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onGetArchiveListFailed", json_str);
  }
}

void Godot3Taptap::downloadArchiveData(String archiveUuid, String archiveFileId,
                                       String localArchivePath) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "downloadArchiveData", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onDownloadArchiveDataFailed", json_str);
    return;
  }

  // 构建请求
  TapCloudSaveGetFileRequest request = {0};
  request.uuid = archiveUuid.alloc_c_string();
  request.file_id = archiveFileId.alloc_c_string();

  // 保存 request_id 和 localArchivePath 的映射，以便回调时使用
  int64_t currentRequestId = next_request_id++;
  if (!localArchivePath.empty()) {
    getDownloadPathsMap()[currentRequestId] = localArchivePath;
    printDebug("Stored download path for request_id " +
               String::num_int64(currentRequestId) + ": " + localArchivePath);
  }

  // 发起异步请求
  TapCloudSave_Result result =
      TapCloudSave_AsyncGetData(TapCloudSave(), currentRequestId, &request);

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to download archive data, error code: ") +
                           String::num_int64(result),
                       "downloadArchiveData", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to download archive data");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onDownloadArchiveDataFailed", json_str);

    // 清理映射
    Dictionary &pathsMap = getDownloadPathsMap();
    if (pathsMap.has(currentRequestId)) {
      pathsMap.erase(currentRequestId);
    }
  }
}

void Godot3Taptap::updateArchive(String archiveUuid, Dictionary metadata,
                                 String archiveFilePath,
                                 String archiveCoverPath) {
  // ===== 打印传入参数 =====
  printDebugVerbose("========================================");
  printDebugVerbose("[updateArchive] Method called with parameters:");
  printDebugVerbose("  archiveUuid: " + archiveUuid);
  printDebugVerbose("  archiveFilePath: " + archiveFilePath);
  printDebugVerbose("  archiveCoverPath: " + archiveCoverPath);
  printDebugVerbose("  metadata keys: " + String::num_int64(metadata.size()));

  // 打印 metadata 内容
  Array keys = metadata.keys();
  for (int i = 0; i < keys.size(); i++) {
    String key = keys[i];
    Variant value = metadata[key];
    String valueStr;
    switch (value.get_type()) {
    case Variant::STRING:
      valueStr = "\"" + value.operator String() + "\"";
      break;
    case Variant::INT:
      valueStr = String::num_int64(value.operator int64_t());
      break;
    case Variant::REAL:
      valueStr = String::num_real(value.operator real_t());
      break;
    case Variant::BOOL:
      valueStr = value.operator bool() ? "true" : "false";
      break;
    case Variant::NIL:
      valueStr = "null";
      break;
    default:
      valueStr = "<complex type>";
    }
    printDebugVerbose("  metadata[\"" + key + "\"] = " + valueStr);
  }
  printDebugVerbose("========================================");
  // ===== 参数日志结束 =====

  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "updateArchive", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    return;
  }

  // 检查archiveFilePath是目录还是文件
  Directory *dir = Directory::_new();
  File *file = File::_new();

  // 将 Godot 路径（user://）转换为系统全局路径
  String globalArchivePath = archiveFilePath;
  if (archiveFilePath.begins_with("user://") ||
      archiveFilePath.begins_with("res://")) {
    globalArchivePath =
        ProjectSettings::get_singleton()->globalize_path(archiveFilePath);
    printDebug("[Path-updateArchive] Converted Godot path to global path:");
    printDebug("[Path-updateArchive]   Original: " + archiveFilePath);
    printDebug("[Path-updateArchive]   Global: " + globalArchivePath);
  }

  String actualFilePath = globalArchivePath;
  String tempZipPath;
  bool needsCleanup = false;

  if (dir->dir_exists(globalArchivePath)) {
    // 是目录，需要先压缩
    // 去除路径末尾的斜杠，避免双斜杠问题
    String cleanPath = globalArchivePath;
    while (cleanPath.ends_with("/") || cleanPath.ends_with("\\")) {
      cleanPath = cleanPath.substr(0, cleanPath.length() - 1);
    }
    // 清理路径中的特殊字符 [ ] 以避免Windows文件系统问题
    cleanPath = cleanPath.replace("[", "_").replace("]", "_");
    tempZipPath = cleanPath + ".cloudsave.zip";
    printDebug("Detected directory, compressing to: " + tempZipPath);

    // 关键修复：在printDebug之后重新创建String，避免Godot::print破坏CharString缓存
    String safeArchivePath(globalArchivePath.utf8().get_data());
    String safeTempZipPath(tempZipPath.utf8().get_data());
    
    if (!zip_archiver || !zip_archiver->zipDirectory(safeArchivePath, safeTempZipPath)) {
      Godot::print_error("Failed to compress directory to ZIP", "updateArchive",
                         __FILE__, __LINE__);
      Dictionary error;
      error["code"] = -1;
      error["message"] = String("Failed to compress directory");
      JSON *json = JSON::get_singleton();
      String json_str = json->print(error);
      emit_signal("onUpdateArchiveFailed", json_str);
      dir->free();
      file->free();
      return;
    }

    actualFilePath = tempZipPath;
    needsCleanup = true;
  } else if (!file->file_exists(globalArchivePath)) {
    Godot::print_error("Archive file or directory does not exist: " +
                           globalArchivePath,
                       "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("Archive file or directory does not exist");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    dir->free();
    file->free();
    return;
  }

  dir->free();
  file->free();

  // 构建请求
  TapCloudSaveUpdateRequest request = {0};

  // 提取metadata中的字段
  String name =
      metadata.has("name") ? metadata["name"].operator String() : String("");
  String summary = metadata.has("summary")
                       ? metadata["summary"].operator String()
                       : String("");
  String extra =
      metadata.has("extra") ? metadata["extra"].operator String() : String("");
  int playtime =
      metadata.has("playtime") ? metadata["playtime"].operator int() : 0;

  // 为空值提供默认值
  if (summary.empty()) {
    summary = "Cloud Save";
    printDebug("[Metadata] summary is empty, using default: \"Cloud Save\"");
  }

  // ===== Metadata 验证 =====
  printDebug("[Metadata Validation] Starting validation...");
  printDebug("[Metadata Validation]   name: " + name);
  printDebug("[Metadata Validation]   summary: " + summary);
  printDebug("[Metadata Validation]   extra: " + extra);
  printDebug("[Metadata Validation]   playtime: " +
             String::num_int64(playtime));

  // 验证 name：不允许空，不允许汉字，60字节以内
  if (name.empty()) {
    Godot::print_error("Metadata validation failed: 'name' cannot be empty",
                       "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'name' is required and cannot be empty");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  CharString nameUtf8 = name.utf8();
  int nameByteLen = nameUtf8.length();
  printDebug("[Metadata Validation]   name byte length: " +
             String::num_int64(nameByteLen));

  if (nameByteLen > 60) {
    Godot::print_error(
        "Metadata validation failed: 'name' exceeds 60 bytes (current: " +
            String::num_int64(nameByteLen) + " bytes)",
        "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'name' must be 60 bytes or less (UTF-8)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 检查 name 是否包含汉字（中文字符）
  bool hasChineseChar = false;
  for (int i = 0; i < name.length(); i++) {
    wchar_t c = name[i];
    // CJK Unified Ideographs: U+4E00 to U+9FFF
    // CJK Extension A: U+3400 to U+4DBF
    if ((c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF)) {
      hasChineseChar = true;
      break;
    }
  }

  if (hasChineseChar) {
    Godot::print_error(
        "Metadata validation failed: 'name' cannot contain Chinese characters",
        "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String(
        "Invalid metadata: 'name' must not contain Chinese characters (汉字)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 验证 summary：500字节以内
  CharString summaryUtf8 = summary.utf8();
  int summaryByteLen = summaryUtf8.length();
  printDebug("[Metadata Validation]   summary byte length: " +
             String::num_int64(summaryByteLen));

  if (summaryByteLen > 500) {
    Godot::print_error(
        "Metadata validation failed: 'summary' exceeds 500 bytes (current: " +
            String::num_int64(summaryByteLen) + " bytes)",
        "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] =
        String("Invalid metadata: 'summary' must be 500 bytes or less (UTF-8)");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);
    if (needsCleanup && !tempZipPath.empty()) {
      deleteRecursive(tempZipPath);
    }
    return;
  }

  // 验证 extra：允许空，1000字节以内
  if (!extra.empty()) {
    CharString extraUtf8 = extra.utf8();
    int extraByteLen = extraUtf8.length();
    printDebug("[Metadata Validation]   extra byte length: " +
               String::num_int64(extraByteLen));

    if (extraByteLen > 1000) {
      Godot::print_error(
          "Metadata validation failed: 'extra' exceeds 1000 bytes (current: " +
              String::num_int64(extraByteLen) + " bytes)",
          "updateArchive", __FILE__, __LINE__);
      Dictionary error;
      error["code"] = -1;
      error["message"] = String(
          "Invalid metadata: 'extra' must be 1000 bytes or less (UTF-8)");
      JSON *json = JSON::get_singleton();
      String json_str = json->print(error);
      emit_signal("onUpdateArchiveFailed", json_str);
      if (needsCleanup && !tempZipPath.empty()) {
        deleteRecursive(tempZipPath);
      }
      return;
    }
  }

  printDebug("[Metadata Validation] All validations passed");
  // ===== Metadata 验证结束 =====

  // 设置请求参数
  request.uuid = archiveUuid.alloc_c_string();
  request.name = name.alloc_c_string();
  request.summary = summary.alloc_c_string();
  request.extra = extra.empty() ? nullptr : extra.alloc_c_string();
  request.playtime = playtime;
  request.data_file_path = actualFilePath.alloc_c_string();
  request.cover_file_path =
      archiveCoverPath.empty() ? nullptr : archiveCoverPath.alloc_c_string();

  // 发起异步请求
  int64_t currentRequestId = next_request_id++;
  TapCloudSave_Result result =
      TapCloudSave_AsyncUpdate(TapCloudSave(), currentRequestId, &request);

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to update archive, error code: ") +
                           String::num_int64(result),
                       "updateArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to update archive");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onUpdateArchiveFailed", json_str);

    // 清理临时ZIP文件
    if (needsCleanup && !tempZipPath.empty()) {
      if (keep_temp_zip_files) {
        printDebug("[Debug] Retaining temp ZIP for debugging: " + tempZipPath);
      } else {
        deleteRecursive(tempZipPath);
      }
    }
  } else {
    printDebug("Update archive request sent successfully");
    // 保存临时文件路径，以便在回调中清理
    if (needsCleanup && !tempZipPath.empty()) {
      getTempFilesMap()[currentRequestId] = tempZipPath;
      printDebug("[Cleanup] Registered temporary file for cleanup: " + tempZipPath +
                 " (request_id: " + String::num_int64(currentRequestId) + ")");
    }
  }
}

void Godot3Taptap::deleteArchive(String archiveUuid) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "deleteArchive", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onDeleteArchiveFailed", json_str);
    return;
  }

  // 发起异步请求
  TapCloudSave_Result result = TapCloudSave_AsyncDelete(
      TapCloudSave(), next_request_id++, archiveUuid.alloc_c_string());

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to delete archive, error code: ") +
                           String::num_int64(result),
                       "deleteArchive", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to delete archive");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onDeleteArchiveFailed", json_str);
  }
}

void Godot3Taptap::getArchiveCover(String archiveUuid, String archiveFileId) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized", "getArchiveCover", __FILE__,
                       __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onGetArchiveCoverFailed", json_str);
    return;
  }

  // 构建请求
  TapCloudSaveGetFileRequest request = {0};
  request.uuid = archiveUuid.alloc_c_string();
  request.file_id = archiveFileId.alloc_c_string();

  // 发起异步请求
  TapCloudSave_Result result =
      TapCloudSave_AsyncGetCover(TapCloudSave(), next_request_id++, &request);

  if (result != TapCloudSave_Result_OK) {
    Godot::print_error(String("Failed to get archive cover, error code: ") +
                           String::num_int64(result),
                       "getArchiveCover", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = result;
    error["message"] = String("Failed to get archive cover");
    JSON *json = JSON::get_singleton();
    String json_str = json->print(error);
    emit_signal("onGetArchiveCoverFailed", json_str);
  }
}

// ==================== 成就系统 ====================

// 解锁成就回调
void Godot3Taptap::OnAchievementUnlock(TapEventID eventID, void* data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::AchievementUnlock) {
    return;
  }

  TapAchievementUnlockResponse* response = (TapAchievementUnlockResponse*)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 解锁请求成功
    result["success"] = true;
    if (response->achievement != nullptr) {
      Dictionary achievement;
      achievement["id"] = String(response->achievement->id);
      achievement["name"] = String(response->achievement->name);
      achievement["current_steps"] = (int64_t)response->achievement->current_steps;
      achievement["newly_unlocked"] = response->achievement->newly_unlocked;
      result["achievement"] = achievement;
    }
    if (response->platinum_achievement != nullptr) {
      Dictionary platinum;
      platinum["id"] = String(response->platinum_achievement->id);
      platinum["name"] = String(response->platinum_achievement->name);
      platinum["current_steps"] = (int64_t)response->platinum_achievement->current_steps;
      platinum["newly_unlocked"] = response->platinum_achievement->newly_unlocked;
      result["platinum_achievement"] = platinum;
    }
    Godot::print(String("Achievement unlock success: ") + 
                 (response->achievement ? String(response->achievement->name) : String("unknown")));
    _singleton->emit_signal("onAchievementUnlockSuccess", result);
  } else {
    // 解锁请求失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    Godot::print_error(String("Achievement unlock failed: ") + String(response->error->message),
                       "OnAchievementUnlock", __FILE__, __LINE__);
    _singleton->emit_signal("onAchievementUnlockFailed", result);
  }
}

// 分步成就增长回调
void Godot3Taptap::OnAchievementIncrement(TapEventID eventID, void* data) {
  if (!Godot3Taptap::_singleton || eventID != TapEventID::AchievementIncrement) {
    return;
  }

  TapAchievementIncrementResponse* response = (TapAchievementIncrementResponse*)data;

  Dictionary result;
  result["request_id"] = response->request_id;

  if (response->error == nullptr) {
    // 步数增加成功
    result["success"] = true;
    if (response->achievement != nullptr) {
      Dictionary achievement;
      achievement["id"] = String(response->achievement->id);
      achievement["name"] = String(response->achievement->name);
      achievement["current_steps"] = (int64_t)response->achievement->current_steps;
      achievement["newly_unlocked"] = response->achievement->newly_unlocked;
      result["achievement"] = achievement;
    }
    if (response->platinum_achievement != nullptr) {
      Dictionary platinum;
      platinum["id"] = String(response->platinum_achievement->id);
      platinum["name"] = String(response->platinum_achievement->name);
      platinum["current_steps"] = (int64_t)response->platinum_achievement->current_steps;
      platinum["newly_unlocked"] = response->platinum_achievement->newly_unlocked;
      result["platinum_achievement"] = platinum;
    }
    Godot::print(String("Achievement increment success: ") + 
                 (response->achievement ? String(response->achievement->name) : String("unknown")));
    _singleton->emit_signal("onAchievementIncrementSuccess", result);
  } else {
    // 步数增加失败
    result["success"] = false;
    result["code"] = response->error->code;
    result["message"] = String(response->error->message);
    Godot::print_error(String("Achievement increment failed: ") + String(response->error->message),
                       "OnAchievementIncrement", __FILE__, __LINE__);
    _singleton->emit_signal("onAchievementIncrementFailed", result);
  }
}

// 解锁成就
void Godot3Taptap::unlockAchievement(String achievementId) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized. Please call initSdk first.",
                       "unlockAchievement", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    emit_signal("onAchievementUnlockFailed", error);
    return;
  }

  TapAchievementUnlockRequest req = {};
  req.achievement_id = achievementId.alloc_c_string();

  TapSDK_Result ret = TapAchievement_AsyncUnlock(
      TapAchievement(), next_request_id++, &req);

  if (ret != TapSDK_Result_OK) {
    Godot::print_error(String("TapAchievement_AsyncUnlock failed, ret=") + 
                           String::num_int64(ret),
                       "unlockAchievement", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = ret;
    error["message"] = String("Failed to initiate achievement unlock request");
    emit_signal("onAchievementUnlockFailed", error);
  } else {
    Godot::print(String("Achievement unlock request sent for: ") + achievementId);
  }
}

// 分步成就增长步数
void Godot3Taptap::incrementAchievement(String achievementId, int steps) {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized. Please call initSdk first.",
                       "incrementAchievement", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = -1;
    error["message"] = String("SDK not initialized");
    emit_signal("onAchievementIncrementFailed", error);
    return;
  }

  TapAchievementIncrementRequest req = {};
  req.achievement_id = achievementId.alloc_c_string();
  req.steps = (uint64_t)steps;

  TapSDK_Result ret = TapAchievement_AsyncIncrement(
      TapAchievement(), next_request_id++, &req);

  if (ret != TapSDK_Result_OK) {
    Godot::print_error(String("TapAchievement_AsyncIncrement failed, ret=") + 
                           String::num_int64(ret),
                       "incrementAchievement", __FILE__, __LINE__);
    Dictionary error;
    error["code"] = ret;
    error["message"] = String("Failed to initiate achievement increment request");
    emit_signal("onAchievementIncrementFailed", error);
  } else {
    Godot::print(String("Achievement increment request sent for: ") + achievementId + 
                 String(", steps: ") + String::num_int64(steps));
  }
}

// 打开成就展示页
void Godot3Taptap::showAchievements() {
  if (!is_initialized) {
    Godot::print_error("SDK not initialized. Please call initSdk first.",
                       "showAchievements", __FILE__, __LINE__);
    return;
  }

  TapSDK_Result ret = TapAchievement_ShowAchievements(TapAchievement());

  if (ret != TapSDK_Result_OK) {
    Godot::print_error(String("TapAchievement_ShowAchievements failed, ret=") + 
                           String::num_int64(ret),
                       "showAchievements", __FILE__, __LINE__);
  } else {
    Godot::print("Achievement page opened successfully");
  }
}

// SDK 生命周期管理
void Godot3Taptap::onUpdate() {
  // 处理 SDK 回调事件，应该在游戏主循环的每帧调用
  TapSDK_RunCallbacks();
}

void Godot3Taptap::shutdown() {
  if (!is_initialized) {
    return;
  }

  Godot::print("Shutting down TapTap SDK...");
  TapSDK_Shutdown();
  is_initialized = false;
}

// ============================================================================
// ZIP压缩/解压相关实现
// ============================================================================

// 递归删除文件或文件夹
bool Godot3Taptap::deleteRecursive(const String &path) {
  Directory *dir = Directory::_new();
  File *file = File::_new();

  if (dir->dir_exists(path)) {
    // 是目录，递归删除
    if (dir->open(path) != Error::OK) {
      printDebug("Failed to open directory: " + path);
      dir->free();
      file->free();
      return false;
    }

    dir->list_dir_begin(true, true); // skipNavigational=true, skipHidden=true
    String fileName = dir->get_next();

    while (fileName != "") {
      String fullPath = path + "/" + fileName;

      if (dir->current_is_dir()) {
        // 递归删除子目录
        if (!deleteRecursive(fullPath)) {
          dir->free();
          file->free();
          return false;
        }
      } else {
        // 删除文件
        if (dir->remove(fullPath) != Error::OK) {
          printDebug("Failed to delete file: " + fullPath);
          dir->free();
          file->free();
          return false;
        }
      }

      fileName = dir->get_next();
    }

    dir->list_dir_end();

    // 删除空目录
    if (dir->remove(path) != Error::OK) {
      printDebug("Failed to delete directory: " + path);
      dir->free();
      file->free();
      return false;
    }

  } else if (file->file_exists(path)) {
    // 是文件，直接删除
    Directory *parentDir = Directory::_new();
    if (parentDir->remove(path) != Error::OK) {
      printDebug("Failed to delete file: " + path);
      parentDir->free();
      dir->free();
      file->free();
      return false;
    }
    parentDir->free();
  }

  dir->free();
  file->free();
  return true;
}