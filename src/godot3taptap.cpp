#include "godot3taptap.h"
#include "OS.hpp"
#include "String.hpp"
#include "Directory.hpp"
#include "taptap_api.h"
#include "taptap_cloudsave.h"
#include "miniz.h"
#include <cstring>
#include <sstream>
#include <windows.h> // For ShellExecuteA, GetModuleFileNameA, etc.

using namespace godot;

// Static instance
Godot3Taptap *Godot3Taptap::_singleton = nullptr;
int64_t Godot3Taptap::next_request_id = 1;

// 懒初始化 Dictionary，避免静态初始化顺序问题
Dictionary& Godot3Taptap::getDownloadPathsMap() {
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
}

Godot3Taptap::Godot3Taptap()
    : is_initialized(false), parent_node(nullptr),
      http_request_profile(nullptr) {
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
    printDebug(String("MAC algorithm: ") +
                 _singleton->mac_token_mac_algorithm);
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
    Dictionary& pathsMap = _singleton->getDownloadPathsMap();
    if (pathsMap.has(requestId)) {
      String localPath = pathsMap[requestId];
      printDebug("Auto-saving downloaded data to: " + localPath);
      
      // 检查数据是否是ZIP格式（检查魔数：PK）
      bool isZip = false;
      if (response->size >= 4) {
        const unsigned char* bytes = (const unsigned char*)response->data;
        isZip = (bytes[0] == 0x50 && bytes[1] == 0x4B); // "PK" magic number
      }
      
      if (isZip) {
        printDebug("Detected ZIP format, extracting...");
        // 解压到目标路径
        if (unzipFromBytes(data_array, localPath)) {
          printDebug("Successfully extracted archive to: " + localPath);
          result["extracted"] = true;
          result["extract_path"] = localPath;
        } else {
          printDebug("Failed to extract archive, saving as raw file");
          // 解压失败，保存为原始文件
          File* file = File::_new();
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
        File* file = File::_new();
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
    Dictionary& pathsMap = _singleton->getDownloadPathsMap();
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
    dict["file_id"] = String(info->file_id);
    dict["name"] = String(info->name);
    dict["save_size"] = info->save_size;
    dict["cover_size"] = info->cover_size;
    dict["summary"] = info->summary ? String(info->summary) : String("");
    dict["extra"] = info->extra ? String(info->extra) : String("");
    dict["playtime"] = info->playtime;
    dict["created_time"] = info->created_time;
    dict["modified_time"] = info->modified_time;
  }

  return dict;
}
// ==================== 调试打印工具 ====================

void Godot3Taptap::printDebug(const String& message) {
#ifdef DEBUG_ENABLED
  Godot::print(message);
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
    emit_signal("onGetUserProfileFailed", "SDK not initialized");
    return;
  }

  if (mac_token_kid.empty() || mac_token_mac_key.empty()) {
    Godot::print_error("User not logged in or MAC token not available",
                       "fetchUserProfile", __FILE__, __LINE__);
    emit_signal("onGetUserProfileFailed", "User not logged in");
    return;
  }

  if (!parent_node) {
    Godot::print_error("Parent node not set. Call setParentNode() first",
                       "fetchUserProfile", __FILE__, __LINE__);
    emit_signal("onGetUserProfileFailed", "Parent node not set");
    return;
  }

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
  printDebug("Current UTC time: " + String::num_int64(time_dict["year"]) +
               "-" + String::num_int64(time_dict["month"]) + "-" +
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
    emit_signal("onGetUserProfileFailed", error_msg);
    return;
  }

  Variant result_data = parse_result->get_result();
  if (result_data.get_type() != Variant::DICTIONARY) {
    emit_signal("onGetUserProfileFailed", "Response is not a dictionary");
    return;
  }

  Dictionary response = result_data;

  // TapTap API 返回格式: { "data": {...}, "success": true, "now": timestamp }
  // GDScript 层期望直接访问 profile.name，所以提取 data 节点
  if (!response.has("data")) {
    emit_signal("onGetUserProfileFailed", "Response missing 'data' field");
    return;
  }

  Variant data_variant = response["data"];
  if (data_variant.get_type() != Variant::DICTIONARY) {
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

  // 保存到缓存
  cached_user_profile = profile;

  emit_signal("onGetUserProfileSuccess", profile);
}

Dictionary Godot3Taptap::getUserProfile() {
  // 同步返回缓存的用户资料
  return cached_user_profile;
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

// ==================== 云存档 ====================

void Godot3Taptap::createArchive(Dictionary metadata, String archiveFilePath,
                                 String archiveCoverPath) {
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
  Directory* dir = Directory::_new();
  File* file = File::_new();
  String actualFilePath = archiveFilePath;
  String tempZipPath;
  bool needsCleanup = false;
  
  if (dir->dir_exists(archiveFilePath)) {
    // 是目录，需要先压缩
    // 去除路径末尾的斜杠，避免双斜杠问题
    String cleanPath = archiveFilePath;
    while (cleanPath.ends_with("/") || cleanPath.ends_with("\\")) {
      cleanPath = cleanPath.substr(0, cleanPath.length() - 1);
    }
    tempZipPath = cleanPath + ".cloudsave.zip";
    printDebug("Detected directory, compressing to: " + tempZipPath);
    
    if (!zipDirectory(archiveFilePath, tempZipPath)) {
      Godot::print_error("Failed to compress directory to ZIP", "createArchive", __FILE__, __LINE__);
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
  } else if (!file->file_exists(archiveFilePath)) {
    Godot::print_error("Archive file or directory does not exist: " + archiveFilePath, "createArchive", __FILE__, __LINE__);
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

  // 设置请求参数 - 使用alloc_c_string()确保字符串生命周期正确
  request.name = name.alloc_c_string();
  request.summary = summary.alloc_c_string();
  request.extra = extra.empty() ? nullptr : extra.alloc_c_string();
  request.playtime = playtime;
  request.data_file_path = actualFilePath.alloc_c_string();
  request.cover_file_path =
      archiveCoverPath.empty() ? nullptr : archiveCoverPath.alloc_c_string();

  // 发起异步请求
  TapCloudSave_Result result =
      TapCloudSave_AsyncCreate(TapCloudSave(), next_request_id++, &request);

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
      deleteRecursive(tempZipPath);
    }
  } else {
    // 注意：成功时需要在回调中清理临时文件
    // 我们可以在回调中通过检查文件名是否包含.cloudsave.zip来判断是否需要清理
    printDebug("Create archive request sent successfully");
    if (needsCleanup) {
      printDebug("Note: Temporary ZIP file created, will be cleaned up after upload: " + tempZipPath);
      // TODO: 在回调成功后删除临时文件
      // 可以考虑维护一个临时文件列表或者在metadata中添加标记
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
    printDebug("Stored download path for request_id " + String::num_int64(currentRequestId) + ": " + localArchivePath);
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
    Dictionary& pathsMap = getDownloadPathsMap();
    if (pathsMap.has(currentRequestId)) {
      pathsMap.erase(currentRequestId);
    }
  }
}

void Godot3Taptap::updateArchive(String archiveUuid, Dictionary metadata,
                                 String archiveFilePath,
                                 String archiveCoverPath) {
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
  Directory* dir = Directory::_new();
  File* file = File::_new();
  String actualFilePath = archiveFilePath;
  String tempZipPath;
  bool needsCleanup = false;
  
  if (dir->dir_exists(archiveFilePath)) {
    // 是目录，需要先压缩
    // 去除路径末尾的斜杠，避免双斜杠问题
    String cleanPath = archiveFilePath;
    while (cleanPath.ends_with("/") || cleanPath.ends_with("\\")) {
      cleanPath = cleanPath.substr(0, cleanPath.length() - 1);
    }
    tempZipPath = cleanPath + ".cloudsave.zip";
    printDebug("Detected directory, compressing to: " + tempZipPath);
    
    if (!zipDirectory(archiveFilePath, tempZipPath)) {
      Godot::print_error("Failed to compress directory to ZIP", "updateArchive", __FILE__, __LINE__);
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
  } else if (!file->file_exists(archiveFilePath)) {
    Godot::print_error("Archive file or directory does not exist: " + archiveFilePath, "updateArchive", __FILE__, __LINE__);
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
  TapCloudSave_Result result =
      TapCloudSave_AsyncUpdate(TapCloudSave(), next_request_id++, &request);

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
      deleteRecursive(tempZipPath);
    }
  } else {
    printDebug("Update archive request sent successfully");
    if (needsCleanup) {
      printDebug("Note: Temporary ZIP file created, will be cleaned up after upload: " + tempZipPath);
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
bool Godot3Taptap::deleteRecursive(const String& path) {
  Directory* dir = Directory::_new();
  File* file = File::_new();
  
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
    Directory* parentDir = Directory::_new();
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

// 递归压缩目录内容到ZIP
bool Godot3Taptap::zipDirectoryRecursive(void* zipArchive, const String& basePath, const String& currentPath) {
  mz_zip_archive* zip = (mz_zip_archive*)zipArchive;
  Directory* dir = Directory::_new();
  File* file = File::_new();
  
  printDebug("Processing directory: " + currentPath);
  
  if (dir->open(currentPath) != Error::OK) {
    Godot::print_error("Failed to open directory: " + currentPath, "zipDirectoryRecursive", __FILE__, __LINE__);
    printDebug("Failed to open directory: " + currentPath);
    dir->free();
    file->free();
    return false;
  }
  
  dir->list_dir_begin(true, true);
  String fileName = dir->get_next();
  
  while (fileName != "") {
    String fullPath = currentPath + "/" + fileName;
    String relativePath = fullPath.substr(basePath.length() + 1, fullPath.length() - basePath.length() - 1); // +1 for the '/'
    
    if (dir->current_is_dir()) {
      // 递归处理子目录
      if (!zipDirectoryRecursive(zip, basePath, fullPath)) {
        dir->free();
        file->free();
        return false;
      }
    } else {
      // 添加文件到ZIP
      file->open(fullPath, File::READ);
      if (file->is_open()) {
        PoolByteArray fileData = file->get_buffer(file->get_len());
        file->close();
        
        // 使用UTF-8编码的相对路径
        CharString pathUtf8 = relativePath.utf8();
        const char* archiveName = pathUtf8.get_data();
        
        // 添加文件到ZIP，压缩级别设置为6 (默认)
        printDebug("Adding file: " + relativePath + " (" + String::num_int64(fileData.size()) + " bytes)");
        if (!mz_zip_writer_add_mem(zip, archiveName, 
                                   fileData.read().ptr(), fileData.size(), 
                                   MZ_DEFAULT_COMPRESSION)) {
          int mz_error = mz_zip_get_last_error(zip);
          const char* error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
          Godot::print_error("Failed to add file to ZIP: " + relativePath + ", miniz error: " + String(error_str), "zipDirectoryRecursive", __FILE__, __LINE__);
          printDebug("Failed to add file to ZIP: " + relativePath);
          printDebug("Miniz error code: " + String::num_int64(mz_error));
          printDebug("Miniz error: " + String(error_str));
          dir->free();
          file->free();
          return false;
        }
        
        printDebug("Added to ZIP: " + relativePath);
      } else {
        Godot::print_error("Failed to open file: " + fullPath, "zipDirectoryRecursive", __FILE__, __LINE__);
        printDebug("Failed to open file for reading: " + fullPath);
        dir->free();
        file->free();
        return false;
      }
    }
    
    fileName = dir->get_next();
  }
  
  dir->list_dir_end();
  dir->free();
  file->free();
  return true;
}

// 将目录压缩为ZIP文件
bool Godot3Taptap::zipDirectory(const String& sourceDirPath, const String& zipFilePath) {
  printDebug("=== Starting ZIP compression ===");
  printDebug("Source directory: " + sourceDirPath);
  printDebug("Target ZIP file: " + zipFilePath);
  
  Directory* dir = Directory::_new();
  
  // 检查源目录是否存在
  if (!dir->dir_exists(sourceDirPath)) {
    Godot::print_error("Source directory does not exist: " + sourceDirPath, "zipDirectory", __FILE__, __LINE__);
    printDebug("Source directory does not exist: " + sourceDirPath);
    dir->free();
    return false;
  }
  
  printDebug("Source directory exists, checking contents...");
  
  // 初始化ZIP writer
  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
  
  CharString zipPathUtf8 = zipFilePath.utf8();
  printDebug("Initializing ZIP writer for: " + zipFilePath);
  printDebug("UTF-8 path length: " + String::num_int64(zipPathUtf8.length()));
  
  if (!mz_zip_writer_init_file(&zip, zipPathUtf8.get_data(), 0)) {
    int mz_error = mz_zip_get_last_error(&zip);
    const char* error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
    Godot::print_error("Failed to create ZIP file: " + zipFilePath + ", miniz error: " + String(error_str), "zipDirectory", __FILE__, __LINE__);
    printDebug("Failed to create ZIP file: " + zipFilePath);
    printDebug("Miniz error code: " + String::num_int64(mz_error));
    printDebug("Miniz error: " + String(error_str));
    dir->free();
    return false;
  }
  
  printDebug("Creating ZIP archive: " + zipFilePath);
  
  // 递归压缩目录
  bool success = zipDirectoryRecursive(&zip, sourceDirPath, sourceDirPath);
  
  // 完成ZIP写入
  printDebug("Finalizing ZIP archive...");
  if (!mz_zip_writer_finalize_archive(&zip)) {
    int mz_error = mz_zip_get_last_error(&zip);
    const char* error_str = mz_zip_get_error_string(static_cast<mz_zip_error>(mz_error));
    Godot::print_error("Failed to finalize ZIP archive, miniz error: " + String(error_str), "zipDirectory", __FILE__, __LINE__);
    printDebug("Failed to finalize ZIP archive");
    printDebug("Miniz error code: " + String::num_int64(mz_error));
    printDebug("Miniz error: " + String(error_str));
    success = false;
  }
  
  mz_zip_writer_end(&zip);
  dir->free();
  
  if (success) {
    File* checkFile = File::_new();
    int64_t fileSize = 0;
    if (checkFile->file_exists(zipFilePath)) {
      checkFile->open(zipFilePath, File::READ);
      fileSize = checkFile->get_len();
      checkFile->close();
    }
    checkFile->free();
    printDebug("Successfully created ZIP archive: " + zipFilePath + " (" + String::num_int64(fileSize) + " bytes)");
    printDebug("=== ZIP compression completed ===");
  } else {
    printDebug("=== ZIP compression FAILED ===");
  }
  
  return success;
}

// 从字节数组解压ZIP到目录
bool Godot3Taptap::unzipFromBytes(const PoolByteArray& zipData, const String& destDirPath) {
  Directory* dir = Directory::_new();
  File* file = File::_new();
  
  // 确保目标目录存在
  if (!dir->dir_exists(destDirPath)) {
    if (dir->make_dir_recursive(destDirPath) != Error::OK) {
      printDebug("Failed to create destination directory: " + destDirPath);
      dir->free();
      file->free();
      return false;
    }
  }
  
  // 初始化ZIP reader
  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
  
  if (!mz_zip_reader_init_mem(&zip, zipData.read().ptr(), zipData.size(), 0)) {
    printDebug("Failed to initialize ZIP reader");
    dir->free();
    file->free();
    return false;
  }
  
  printDebug("Extracting ZIP to: " + destDirPath);
  
  // 获取ZIP中的文件数量
  int fileCount = (int)mz_zip_reader_get_num_files(&zip);
  printDebug("ZIP contains " + String::num_int64(fileCount) + " files");
  
  bool success = true;
  
  for (int i = 0; i < fileCount; i++) {
    mz_zip_archive_file_stat fileStat;
    if (!mz_zip_reader_file_stat(&zip, i, &fileStat)) {
      printDebug("Failed to get file stat for index: " + String::num_int64(i));
      success = false;
      break;
    }
    
    String fileName = String(fileStat.m_filename);
    
    // 跳过目录条目
    if (fileStat.m_is_directory) {
      continue;
    }
    
    // 构建完整的输出路径
    String outputPath = destDirPath + "/" + fileName;
    
    // 确保文件的父目录存在
    int lastSlash = fileName.find_last("/");
    if (lastSlash >= 0) {
      String parentDir = destDirPath + "/" + fileName.substr(0, lastSlash);
      if (!dir->dir_exists(parentDir)) {
        if (dir->make_dir_recursive(parentDir) != Error::OK) {
          printDebug("Failed to create directory: " + parentDir);
          success = false;
          break;
        }
      }
    }
    
    // 解压文件到内存
    size_t uncompSize;
    void* pData = mz_zip_reader_extract_to_heap(&zip, i, &uncompSize, 0);
    if (!pData) {
      printDebug("Failed to extract file: " + fileName);
      success = false;
      break;
    }
    
    // 写入文件
    file->open(outputPath, File::WRITE);
    if (!file->is_open()) {
      printDebug("Failed to create output file: " + outputPath);
      mz_free(pData);
      success = false;
      break;
    }
    
    PoolByteArray fileData;
    fileData.resize(uncompSize);
    {
      PoolByteArray::Write w = fileData.write();
      memcpy(w.ptr(), pData, uncompSize);
    }
    
    file->store_buffer(fileData);
    file->close();
    mz_free(pData);
    
    printDebug("Extracted: " + fileName);
  }
  
  mz_zip_reader_end(&zip);
  dir->free();
  file->free();
  
  if (success) {
    printDebug("Successfully extracted ZIP to: " + destDirPath);
  }
  
  return success;
}
