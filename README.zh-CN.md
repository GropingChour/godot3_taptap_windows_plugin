# TapTap SDK GDNative 插件 - Godot 3.x

一个专为 Godot 3.x 设计的 Windows 平台 GDNative C++ 插件，封装了 TapTap SDK，提供包括登录、正版验证、DLC 管理、内购和云存档在内的无缝集成服务。

[English](README.md) | 简体中文

## 功能特性

- 🔐 **TapTap 登录** - 通过 TapTap 账号进行用户认证
- ✅ **正版验证** - 游戏版权验证
- 🎮 **DLC 管理** - DLC 商品查询和购买
- 💰 **内购系统** - 完整的 IAP 支付流程
- 📜 **合规认证** - 防沉迷系统集成
- ☁️ **云存档** - 跨设备存档同步

## 项目结构

```
├── src/                          # C++ 源文件
│   ├── taptap.h/cpp              # TapTap 单例封装（23个方法，22个信号）
│   └── gdlibrary.cpp             # GDNative 注册
├── sdk/                          # TapTap SDK（仅 Windows）
│   ├── taptap_api.h              # SDK 头文件
│   ├── taptap_cloudsave.h
│   ├── taptap_api.dll            # 运行时库
│   └── taptap_api.lib            # 导入库
├── demo/                         # 演示项目和测试界面
│   ├── Main.tscn                 # 测试场景
│   ├── TestTapTap.gd             # 测试脚本
│   └── addons/godot3_taptap/     # 插件文件
└── SConstruct                    # 构建配置
```

## 系统要求

- **平台**: Windows 10/11 (x64)
- **Godot**: 3.6+
- **构建工具**:
  - Python 3.x
  - SCons
  - MSVC (Visual Studio 2019+)
  - Git（用于 godot-cpp 子模块）

## 快速开始

### 1. 克隆仓库

```bash
git clone <repository-url>
cd godot3_taptap_windows_plugin
git submodule update --init --recursive
```

### 2. 构建

```bash
# 首先构建 godot-cpp
cd godot-cpp
scons platform=windows bits=64 target=release generate_bindings=yes -j4
cd ..

# 构建插件
scons
```

构建过程会自动：
- 编译插件 DLL
- 复制 SDK DLL 到输出目录
- 生成 `compile_commands.json` 用于 IDE 支持

**构建输出**: `demo/addons/godot3_taptap/bin/libgodot3taptap.dll`

### 3. 在 Godot 编辑器中设置

1. 在 Godot 中打开 `demo/` 文件夹作为项目
2. 导航到 `res://addons/godot3_taptap/bin/libgodot3taptap.gdnlib`
3. 在检查器中，勾选 **Singleton** 复选框 ☑️
4. 保存并重启编辑器

### 4. 验证安装

```gdscript
func _ready():
    if Engine.has_singleton("TapTap"):
        print("✓ TapTap 加载成功")
    else:
        print("✗ TapTap 单例加载失败")
```

## 使用方法

### 基础初始化

```gdscript
extends Node

func _ready():
    # 连接信号
    TapTap.connect("sdk_initialized", self, "_on_sdk_initialized")
    TapTap.connect("login_success", self, "_on_login_success")
    TapTap.connect("login_failed", self, "_on_login_failed")
    
    # 初始化 SDK
    var client_id = "your_taptap_client_id"
    var client_token = "your_client_token"
    TapTap.initSdk(client_id, client_token, true, false)

func _on_sdk_initialized():
    print("SDK 初始化完成，可以使用了")
    TapTap.login(true, false)

func _on_login_success(user_id, user_name):
    print("登录成功: ", user_name)

func _on_login_failed(error_code, error_msg):
    print("登录失败: ", error_msg)
```

### 可用方法

**SDK 初始化**
- `initSdk(clientId, clientToken, enableLog, withIAP)`
- `initSdkWithEncryptedToken(clientId, encryptedToken, enableLog, withIAP)`

**用户认证**
- `login(useProfile, useFriends)`
- `isLogin() -> bool`
- `getUserProfile() -> String` (JSON 格式)
- `logout()`
- `logoutThenRestart()`

**正版验证与 DLC**
- `checkLicense(forceCheck)`
- `queryDLC(skuIds: Array)`
- `purchaseDLC(skuId: String)`

**云存档**
- `uploadCloudSave(saveData: String)`
- `downloadCloudSave()`
- `deleteCloudSave()`

**内购**
- `queryProduct(skuIds: Array)`
- `purchaseProduct(skuId: String)`
- `finishPurchase(purchaseToken: String)`

### 信号参考

所有操作都是异步的，通过信号返回结果：

| 操作 | 成功信号 | 失败信号 |
|-----------|---------------|----------------|
| SDK 初始化 | `sdk_initialized` | - |
| 登录 | `login_success(user_id, user_name)` | `login_failed(code, msg)` |
| 正版验证 | `check_license_success(is_valid)` | `check_license_failed(code, msg)` |
| DLC 查询 | `query_dlc_success(dlc_data)` | `query_dlc_failed(code, msg)` |
| DLC 购买 | `purchase_dlc_success(order_id)` | `purchase_dlc_failed(code, msg)` |
| 云存档 | `cloud_save_success(data)` | `cloud_save_failed(code, msg)` |
| 商品查询 | `query_product_success(products)` | `query_product_failed(code, msg)` |
| 商品购买 | `purchase_success(order_id)` | `purchase_failed(code, msg)` |

## 开发指南

### 构建命令

```bash
scons                    # 增量构建
scons -c                 # 清理构建产物
scons -c ; scons         # 完全重新构建（修改头文件后推荐）
```

### 添加新的 SDK 方法

1. 在 `src/taptap.h` 中声明方法
2. 在 `src/taptap.cpp::_register_methods()` 中注册：
   ```cpp
   register_method("method_name", &TapTap::method_name);
   register_signal<TapTap>("signal_name", "param1", GODOT_VARIANT_TYPE_STRING);
   ```
3. 实现静态回调处理函数
4. 调用 SDK 函数并传递回调

### 调试

- 构建包含调试符号（`/Z7` 标志）
- 将 Visual Studio 调试器附加到 Godot 进程
- 在回调处理函数中添加打印语句以验证信号发射

## 项目架构

### 单例模式

插件使用单例模式，在全局可通过 `TapTap` 访问：

```
GDScript → TapTap 方法 → C++ SDK → 静态回调 → Godot 信号 → GDScript 处理函数
```

示例：`TapTap.login()` → `TapLogin()` → `OnAuthorizeFinished()` → `emit_signal("login_success")`

### 文件组织

- **src/taptap.h** - 类定义，包含 23 个公共方法
- **src/taptap.cpp** - 实现，包含 22 个信号注册
- **src/gdlibrary.cpp** - GDNative 入口点（最小化，只注册 TapTap）
- **SConstruct** - 构建脚本，包含自动化后处理操作

## 故障排除

**单例未加载**
- 验证 `.gdnlib` 文件中 `singleton=true` 已设置
- 检查 Godot 项目设置 → 自动加载
- 修改后重启 Godot 编辑器

**找不到 DLL**
- 构建会自动复制 `taptap_api.dll` 到 bin 目录
- 检查构建输出中的 "✓ Copied taptap_api.dll" 信息
- 验证 `demo/addons/godot3_taptap/bin/` 中两个 DLL 都存在

**信号未接收**
- 确保 `connect()` 调用中的信号名称完全匹配
- 检查 `_register_methods()` 中的注册
- 验证回调是否被触发（添加打印语句）

**Clangd/IDE 错误**
- 重新构建以重新生成 `compile_commands.json`
- 检查 `.clangd` 配置中没有不兼容的标志（如 `-fPIC`）

## 依赖项

- **godot-cpp** - Git 子模块，GDNative 的 C++ 绑定
- **TapTap SDK** - 专有 Windows 二进制文件（包含在 `sdk/` 中）
- **构建工具** - Python 3、SCons、MSVC 2019+

## 许可证

详见 LICENSE 文件。

## 贡献

开发指南请参见 [`.github/copilot-instructions.md`](.github/copilot-instructions.md)。

## 技术支持

- 查看 `demo/` 中的演示项目获取工作示例
- 查看测试场景 `Main.tscn` 了解 UI 集成模式
- 查看 `TestTapTap.gd` 中的信号处理实现
