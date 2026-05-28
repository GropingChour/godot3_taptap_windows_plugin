# TapTap 加密工具新架构说明

## 📦 文件结构

```
addons/godot3_taptap/editor/
├── taptap_config.json              # 配置文件（Client Token 和密钥）
├── taptap_encryption_base.gd       # 加密基类（所有工具的父类）
├── generate_random_key.gd          # 生成随机密钥
├── encrypt_token.gd                # Token 加密工具
├── generate_key_windows.gd         # Windows 平台密钥生成
├── generate_key_android.gd         # Android 平台密钥生成
├── generate_key_ios.gd             # iOS 平台密钥生成
└── taptap_config_window_new.gd     # 图形界面工具
```

## 🏗️ 架构设计

### 1. 配置文件 (`taptap_config.json`)

集中管理敏感配置：

```json
{
	"client_token": "你的TapTap Client Token",
	"encryption_key": "TapTapXXXXXXXXXXXXXXXX"
}
```

**优点**：
- 配置与代码分离
- 易于修改和管理
- 可以被 .gitignore 忽略

### 2. 基类 (`taptap_encryption_base.gd`)

继承自 `EditorScript`，提供通用功能：

**核心方法**：
- `load_config()` / `save_config()` - 配置管理
- `encrypt_token()` / `decrypt_token()` - 加密/解密
- `generate_random_key()` - 密钥生成
- `save_key_to_platform_file()` - 平台文件写入（抽象方法）

**子类继承**：
```gdscript
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

func save_key_to_platform_file(key: String) -> bool:
	# 实现平台特定的文件写入逻辑
	pass
```

### 3. 工具脚本

#### A. 密钥生成工具 (`generate_random_key.gd`)

**功能**：生成随机密钥并打印

**使用方式**：
- **命令行**：`File → Run → generate_random_key.gd`
- **GUI调用**：`generate_and_return_key()`

**输出**：
```
🎲 TapTap 随机密钥生成器
  TapTapABCD1234EFGH5678
```

#### B. Token 加密工具 (`encrypt_token.gd`)

**功能**：从配置读取 Token 和密钥，生成加密 Token

**使用方式**：
- **命令行**：`File → Run → encrypt_token.gd`
- **GUI调用**：
  - `encrypt_from_config()` - 从配置加密
  - `encrypt_custom(token, key)` - 自定义加密

**输出**：
```
🔐 TapTap Token 加密工具
加密后的 Token：
  SGFwcHlFbmNvZGluZw==...
```

#### C. 平台密钥生成工具

**Windows** (`generate_key_windows.gd`)：
- 写入路径：`addons/godot3_taptap/bin/taptap_decrypt_key.txt`
- 格式：纯文本 + 注释

**Android** (`generate_key_android.gd`)：
- 写入路径：
  - `android/build/.../raw/taptap_decrypt_key.txt`
  - `android/build/.../values/taptap_keys.xml`
- 格式：RAW 文本 + XML 资源

**iOS** (`generate_key_ios.gd`)：
- 写入路径：`ios/plugins/godot3_taptap/godot3_taptap.gdip`
- 格式：ConfigFile（.ini 风格）
- 配置位置：`[plist] → TapTapDecryptKey:string_input`

### 4. 图形界面 (`taptap_config_window_new.gd`)

**功能模块**：

1. **配置管理**
   - 加载/保存 `taptap_config.json`
   - 编辑 Client Token 和加密密钥

2. **密钥生成**
   - 一键生成随机密钥
   - 自动填入输入框

3. **Token 加密**
   - 使用配置加密
   - 显示加密结果
   - 提供使用示例

4. **平台保存**
   - 一键保存到 Windows/Android/iOS 密钥文件
   - 实时反馈操作结果

**启动方式**：
```
Project → Tools → TapTap 加密配置
```

## 🚀 使用流程

### 方式 1：命令行（EditorScript）

```bash
# 1. 生成随机密钥
File → Run → generate_random_key.gd
# 复制输出的密钥

# 2. 编辑配置文件
# 打开 addons/godot3_taptap/editor/taptap_config.json
# 设置 client_token 和 encryption_key

# 3. 加密 Token
File → Run → encrypt_token.gd
# 复制输出的加密 Token

# 4. 保存密钥到平台文件
File → Run → generate_key_windows.gd  # 或 android/ios
```

### 方式 2：图形界面（推荐）

```bash
# 1. 打开配置窗口
Project → Tools → TapTap 加密配置

# 2. 输入 Client Token

# 3. 点击 "生成随机密钥"

# 4. 点击 "保存配置"

# 5. 点击 "生成加密 Token"

# 6. 复制加密结果

# 7. 点击 "保存 XXX 密钥"（根据目标平台）
```

## 🔧 开发者接口

### 在 GDScript 中调用工具方法

```gdscript
# 创建工具实例
var random_key_tool = preload("res://addons/godot3_taptap/editor/generate_random_key.gd").new()
var encrypt_tool = preload("res://addons/godot3_taptap/editor/encrypt_token.gd").new()

# 生成随机密钥
var new_key = random_key_tool.generate_random_key()
print("新密钥: ", new_key)

# 加密 Token
var result = encrypt_tool.encrypt_custom("plain_token", "encryption_key")
if result["success"]:
	print("加密Token: ", result["encrypted_token"])
else:
	print("错误: ", result["error"])

# 加载配置
var config = encrypt_tool.load_config()
print("Client Token: ", config.get("client_token", ""))
```

### 扩展新平台

创建新平台的密钥生成脚本：

```gdscript
tool
extends "res://addons/godot3_taptap/editor/taptap_encryption_base.gd"

const KEY_FILE_PATH = "res://your/platform/path/key.txt"

func get_platform_key_path() -> String:
	return KEY_FILE_PATH

func save_key_to_platform_file(key: String) -> bool:
	# 实现平台特定的文件写入逻辑
	var file = File.new()
	if file.open(ProjectSettings.globalize_path(KEY_FILE_PATH), File.WRITE) == OK:
		file.store_string(key)
		file.close()
		return true
	return false

func _run():
	print_separator()
	print("🔑 Your Platform 密钥生成工具")
	print_separator()
	
	var key = get_encryption_key()
	if validate_key(key) and save_key_to_platform_file(key):
		print("✅ 成功！密钥: ", key)
	else:
		print("❌ 失败")
	
	print_separator()
```

## 📝 配置文件管理

### 加入版本控制

**.gitignore** 配置：
```gitignore
# TapTap 配置文件（包含敏感信息）
addons/godot3_taptap/editor/taptap_config.json

# 平台密钥文件
addons/godot3_taptap/bin/taptap_decrypt_key.txt
android/build/Godot3TapTap/src/main/res/raw/taptap_decrypt_key.txt
android/build/Godot3TapTap/src/main/res/values/taptap_keys.xml
```

### 团队协作

**示例配置模板**（提交到版本控制）：
```json
{
	"client_token": "",
	"encryption_key": "TapTapz9mdoNZSItSxJOvG",
	"_comments": {
		"client_token": "从 TapTap 开发者中心获取",
		"encryption_key": "运行 generate_random_key.gd 生成"
	}
}
```

每个开发者：
1. 复制模板到 `taptap_config.json`
2. 填入自己的 Client Token
3. 生成个人密钥
4. 不提交实际配置文件

## 🔐 安全建议

### 1. 密钥管理
- ✅ 每个项目使用独立密钥
- ✅ 定期更换密钥
- ✅ 不在代码中硬编码密钥
- ❌ 不将配置文件提交到公开仓库

### 2. CI/CD 集成
```bash
# 在 CI 环境中设置环境变量
export TAPTAP_CLIENT_TOKEN="..."
export TAPTAP_ENCRYPTION_KEY="..."

# 动态生成配置文件
echo "{\"client_token\": \"$TAPTAP_CLIENT_TOKEN\", \"encryption_key\": \"$TAPTAP_ENCRYPTION_KEY\"}" > taptap_config.json
```

### 3. 生产环境
- 使用专用的加密密钥
- 考虑使用密钥管理服务（如 AWS KMS、Azure Key Vault）
- 实施密钥轮换策略

## 🆚 与旧架构对比

| 特性 | 旧架构 | 新架构 |
|------|--------|--------|
| 配置方式 | 脚本内硬编码 | JSON 配置文件 |
| 密钥生成 | 分散在各脚本 | 统一基类方法 |
| 平台支持 | 独立脚本 | 继承架构 |
| GUI 工具 | 独立实现 | 调用通用方法 |
| 代码复用 | 低 | 高 |
| 可扩展性 | 低 | 高 |

## 📚 API 参考

### `taptap_encryption_base.gd`

**配置管理**：
- `load_config() -> Dictionary`
- `save_config(config: Dictionary) -> bool`
- `get_client_token() -> String`
- `get_encryption_key() -> String`
- `set_client_token(token: String) -> bool`
- `set_encryption_key(key: String) -> bool`

**加密/解密**：
- `encrypt_token(plain_text: String, key: String = "") -> String`
- `decrypt_token(encrypted_base64: String, key: String = "") -> String`

**密钥生成**：
- `generate_random_key() -> String`

**平台写入**（子类实现）：
- `save_key_to_platform_file(key: String) -> bool`
- `get_platform_key_path() -> String`

**验证**：
- `validate_token(token: String) -> bool`
- `validate_key(key: String) -> bool`

## 🎉 总结

新架构的优势：
- ✅ **模块化**：基类 + 子类继承，代码复用度高
- ✅ **配置化**：敏感信息外部管理，易于维护
- ✅ **双模式**：命令行 + GUI，适应不同使用场景
- ✅ **可扩展**：新增平台只需继承基类
- ✅ **安全性**：配置与代码分离，便于保护
- ✅ **一致性**：统一的加密算法和工作流程

适用场景：
- 🎮 单人开发：使用 GUI 快速配置
- 👥 团队协作：每人独立配置，不互相干扰
- 🤖 CI/CD：脚本化调用工具方法
- 🔄 多平台：统一工作流程，一键生成各平台密钥
