# TapTap SDK 平台差异说明

本文档详细说明 **Windows PC 平台** 与 **移动端（Android/iOS）** 使用 TapTap SDK 的关键差异。

## 目录

- [SDK 架构差异](#sdk-架构差异)
- [初始化差异](#初始化差异)
- [登录流程差异](#登录流程差异)
- [其他功能差异](#其他功能差异)
- [开发建议](#开发建议)

---

## SDK 架构差异

### Windows PC 平台 (C++ SDK)

- **SDK 类型**: Native C++ 静态/动态库
- **接口方式**: C API + 回调函数
- **运行环境**: 必须通过 TapTap 客户端启动游戏
- **依赖**: `taptap_api.dll` 和 TapTap 客户端进程
- **文档**: [PC C++ SDK 快速开始](https://developer.taptap.cn/docs/pc/cpp-sdk/quickstart/)

### 移动端 (Android/iOS)

- **SDK 类型**: 
  - Android: Java/Kotlin SDK (AAR)
  - iOS: Objective-C/Swift SDK (Framework)
- **接口方式**: 高级封装的异步 API
- **运行环境**: 独立运行或调用 TapTap 应用
- **依赖**: TapTap 应用（可选，用于更好的用户体验）
- **文档**: [移动端 SDK 文档](https://developer.taptap.cn/docs/sdk/taptap-login/guide/)

---

## 初始化差异

### Windows PC 平台

#### 1. 启动前检查

```cpp
// 必须在初始化前调用
if (TapSDK_RestartAppIfNecessary()) {
    // 返回 true 表示需要重启
    // SDK 会自动通过 TapTap 客户端重启游戏
    // 当前进程应立即退出
    return;
}
```

**原因**: PC 游戏可能通过双击启动（非 TapTap 客户端），此时需要重新启动以建立与 TapTap 平台的连接。

#### 2. 初始化是同步的，但结果通过信号异步返回

```cpp
TapSDK_Init_Result result = TapSDK_Init(clientId, clientToken);
```

**返回值**:
- `TapSDK_Init_Result::OK` - 初始化成功
- `TapSDK_Init_Result::NoPlatform` - 未找到 TapTap 平台（未安装或未运行）
- `TapSDK_Init_Result::NotLaunchedByPlatform` - 未通过 TapTap 客户端启动
- `TapSDK_Init_Result::PlatformVersionMismatch` - 平台版本不匹配
- `TapSDK_Init_Result::FailedGeneric` - 通用错误

**信号**:
```gdscript
signal onInitSuccess()
signal onInitFailed(error_code: int, error_message: String)
```

#### 3. 必须在游戏主循环中调用回调处理

```cpp
void _process(float delta) {
    TapSDK_RunCallbacks();  // 处理所有异步回调
}
```

**重要**: 如果不调用 `TapSDK_RunCallbacks()`，所有异步操作（登录、许可证检查等）的回调都不会触发。

### 移动端

#### 初始化是简单的同步调用

```gdscript
# Android/iOS
TapTap.initSdk(clientId, clientToken, enableLog)
# 调用完成后立即可用，无需等待回调
```

**特点**:
- 不需要检查启动方式
- 没有初始化失败的可能（配置错误会在后续调用时报错）
- 不需要主循环处理

**兼容性处理**:

为了统一接口，GDScript 层在移动端会模拟发送 `onInitSuccess` 信号：

```gdscript
func initSdk(clientId: String, clientToken: String, enableLog: bool = false, withIAP: bool = false):
    singleton.initSdk(clientId, clientToken, enableLog, withIAP)
    
    var isMobile = OS.has_feature("mobile")
    if isMobile:
        # 移动端同步初始化，立即发送成功信号
        call_deferred("emit_signal", "onInitSuccess")
```

---

## 登录流程差异

### Windows PC 平台

#### 1. 静默登录（无 UI）

```cpp
TapUser_AsyncAuthorize(useProfile, useFriends, OnAuthorizeFinished, userData);
```

**特点**:
- **不弹出任何窗口**
- 利用 TapTap 客户端已登录状态进行静默授权
- 用户无感知（除非未登录 TapTap 客户端）

#### 2. 回调驱动

```cpp
void OnAuthorizeFinished(TapEventID eventID, void* data) {
    if (eventID == TapEventID::AuthorizeFinished) {
        AuthorizeFinishedResponse* response = 
            static_cast<AuthorizeFinishedResponse*>(data);
            
        if (response->result == TapResult::Success) {
            // 登录成功，解析用户信息
        } else {
            // 登录失败，检查 response->errorMsg
        }
    }
}
```

**建议**: 在调用 `login()` 前显示加载提示，在回调中隐藏。

#### 3. 权限范围

- `basic_info`: openId + unionId（静默授权）
- `public_profile`: + 昵称 + 头像（需要用户在 TapTap 客户端首次确认）
- `user_friends`: + 好友列表（需要确认）

### 移动端

#### 1. 交互式登录（有 UI）

```gdscript
TapTap.login(useProfile, useFriends)
```

**特点**:
- 会拉起 TapTap 应用或打开网页进行授权
- 用户可以看到授权界面并手动确认
- `basic_info` 权限支持无感登录（已安装 TapTap 应用时）

#### 2. 统一的信号回调

```gdscript
signal onLoginSuccess()
signal onLoginFail(error_message: String)
signal onLoginCancel()
```

#### 3. 权限范围

移动端权限请求会显示在授权界面上，用户可以选择性授权。

---

## 其他功能差异

### 许可证检查 (License Check)

#### Windows PC

```cpp
TapLicense_Check(OnGamePlayableStatusChanged, userData);
```

- 检查游戏是否通过 TapTap 购买/分发
- 可以检测盗版
- 结果通过 `OnGamePlayableStatusChanged` 回调返回

#### 移动端

移动端许可证检查通常依赖应用商店的购买验证机制，不使用 TapTap SDK 的许可证检查功能。

### DLC 管理

#### Windows PC

```cpp
TapLicense_QueryDLC(dlcId, OnDLCPlayableStatusChanged, userData);
```

- 支持完整的 DLC 查询和下载功能
- 必须配合 TapTap 客户端使用

#### 移动端

移动端 DLC 通常通过 IAP（内购）实现，而非独立的 DLC 系统。

### 内购 (IAP)

#### Windows PC

使用 TapTap 的 IAP 系统，集成到 C++ SDK 中：

```cpp
// 查询商品
TapIAP_QueryProductDetails(productIds, count, OnProductDetailsResponse);

// 购买
TapIAP_LaunchBillingFlow(productId, OnPurchaseUpdated);
```

#### 移动端

- Android: Google Play Billing / 华为 IAP / TapTap Payment
- iOS: App Store IAP

不同平台使用不同的 IAP SDK。

### 云存档 (Cloud Save)

#### 共同点

Windows 和移动端都支持云存档功能，API 接口相似。

#### 差异

- **Windows**: 通过 TapTap 客户端同步
- **移动端**: 通过 TapTap 云端服务同步

---

## 开发建议

### 1. 使用统一的 GDScript 接口

本插件提供的 `taptap.gd` 已经处理了平台差异，建议游戏代码统一使用信号方式：

```gdscript
func _ready():
    TapTap.connect("onInitSuccess", self, "_on_taptap_init_success")
    TapTap.connect("onInitFailed", self, "_on_taptap_init_failed")
    TapTap.connect("onLoginSuccess", self, "_on_taptap_login_success")
    
    TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN)

func _on_taptap_init_success():
    print("TapTap initialized")
    TapTap.login(true, false)  # 请求 public_profile

func _on_taptap_init_failed(error_code, error_message):
    print("Init failed: ", error_message)
    # Windows 平台可能失败，需要提示用户从 TapTap 启动游戏
```

### 2. Windows 平台注意事项

#### 必须通过 TapTap 客户端启动

在游戏启动界面添加提示：

```gdscript
if OS.get_name() == "Windows":
    if not TapTap.is_initialized():
        show_error_message(
            "请通过 TapTap 客户端启动游戏\n" +
            "Please launch the game from TapTap client"
        )
```

#### 处理初始化失败

```gdscript
func _on_taptap_init_failed(error_code, error_message):
    match error_code:
        1:  # NoPlatform
            show_error("未检测到 TapTap 客户端，请安装后重试")
        2:  # NotLaunchedByPlatform
            show_error("请从 TapTap 客户端启动游戏")
        3:  # PlatformVersionMismatch
            show_error("TapTap 客户端版本过旧，请更新")
```

#### 在主循环中处理回调

已在 C++ 插件中自动处理，无需手动调用。

### 3. 移动端注意事项

#### 检查 TapTap 应用安装

```gdscript
if OS.has_feature("mobile"):
    # 移动端可选：检查是否安装 TapTap 应用以获得更好体验
    # 如果未安装，会降级到网页授权
    pass
```

#### 处理用户取消登录

```gdscript
func _on_taptap_login_cancel():
    print("User cancelled login")
    # 移动端用户可能会取消授权界面
```

### 4. 跨平台最佳实践

#### 使用加密的 Client Token

```gdscript
# 使用加密工具生成 encrypted_token
const ENCRYPTED_TOKEN = "your_encrypted_token_here"

TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN)
```

#### 统一错误处理

```gdscript
func _on_taptap_login_fail(error_message):
    if OS.get_name() == "Windows":
        # Windows 静默登录失败可能是 TapTap 客户端未登录
        show_error("请先登录 TapTap 客户端")
    else:
        # 移动端登录失败显示具体错误
        show_error("登录失败：" + error_message)
```

#### 条件编译不同平台功能

```gdscript
func check_license():
    if OS.get_name() == "Windows":
        # Windows 支持许可证检查
        TapTap.checkLicense()
    else:
        # 移动端跳过（使用应用商店验证）
        pass
```

---

## 总结对比表

| 特性 | Windows PC | 移动端 (Android/iOS) |
|------|-----------|---------------------|
| **初始化** | 同步调用 + 异步信号 | 同步调用 |
| **启动检查** | 必须（RestartAppIfNecessary） | 不需要 |
| **登录 UI** | 静默（无窗口） | 交互式（拉起应用/网页） |
| **回调处理** | 需要主循环调用 | 自动处理 |
| **许可证检查** | 支持（反盗版） | 不支持 |
| **DLC 系统** | 原生支持 | 通过 IAP 实现 |
| **依赖** | TapTap 客户端（强制） | TapTap 应用（可选） |
| **错误处理** | 详细错误码 | 简化错误信息 |
| **云存档** | 支持 | 支持 |
| **IAP** | TapTap IAP | 各平台原生 IAP |

---

## 参考链接

- [TapTap PC C++ SDK 文档](https://developer.taptap.cn/docs/pc/cpp-sdk/)
- [TapTap 移动端 SDK 文档](https://developer.taptap.cn/docs/sdk/)
- [TapTap 开发者中心](https://developer.taptap.cn/)

---

**最后更新**: 2024-01-XX  
**版本**: 1.0  
**维护者**: Godot3 TapTap Plugin
