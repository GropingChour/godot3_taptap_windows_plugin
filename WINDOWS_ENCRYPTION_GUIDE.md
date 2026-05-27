# TapTap Windows 平台密钥和加密配置指南

## 📦 密钥管理

### Windows 平台密钥文件位置
```
demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt
```

### 生成密钥的三种方式

#### 方式 1: PowerShell 脚本（推荐）
```powershell
# 在项目根目录执行
.\generate_secure_key_windows.ps1
```

**优点**：
- 快速便捷
- 自动创建目录
- 命令行友好

#### 方式 2: Godot 编辑器脚本
```
File → Run (Ctrl+Shift+X)
选择: demo/addons/godot3_taptap/editor/generate_secure_key_windows.gd
```

**优点**：
- 集成在编辑器中
- 可视化输出
- 跨平台兼容

#### 方式 3: 手动创建
1. 创建文件：`demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt`
2. 生成 22 位随机密钥（格式：TapTap + 16位字母数字）
3. 将密钥写入文件（可包含注释行，以 # 开头）

示例文件内容：
```
# TapTap Windows 平台加密密钥
# 请妥善保管此密钥
TapTapABCD1234EFGH5678
```

## 🔐 Token 加密

### 使用加密工具
```
File → Run (Ctrl+Shift+X)
选择: demo/addons/godot3_taptap/editor/encrypt_token_tool.gd
```

**步骤**：
1. 打开 `encrypt_token_tool.gd`
2. 修改 `PLAIN_TOKEN` 为你的 TapTap Client Token
3. 修改 `ENCRYPTION_KEY` 为生成的密钥
4. 运行脚本（Ctrl+Shift+X）
5. 复制输出的加密 Token

## 💻 在代码中使用

### GDScript 初始化
```gdscript
extends Node

const CLIENT_ID = "wpyjvbc5f2jnqqlgfr"
const ENCRYPTED_TOKEN = "你的加密Token..."  # 从加密工具获取

func _ready():
    # 连接信号
    TapTap.connect("onLoginSuccess", self, "_on_login_success")
    TapTap.connect("onLoginFail", self, "_on_login_fail")
    
    # 使用加密 Token 初始化（推荐）
    TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)

func _on_login_success():
    print("登录成功")

func _on_login_fail(message: String):
    print("登录失败: ", message)
```

### C++ 插件内部实现
插件会自动：
1. 从 `demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt` 读取密钥
2. 使用 XOR 算法解密 Base64 编码的 Token
3. 调用 TapTap SDK 进行初始化

## 🔒 安全最佳实践

### .gitignore 配置
```gitignore
# TapTap 密钥文件 - 不要提交！
demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt

# 如果你创建了测试脚本
demo/addons/godot3_taptap/editor/encrypt_token_tool.gd
```

### 密钥格式要求
- **长度**：建议 16-32 个字符
- **前缀**：TapTap（便于识别）
- **字符集**：字母数字组合（避免特殊字符）
- **示例**：`TapTapABCD1234EFGH5678`

### 团队协作
1. **开发环境**：每个开发者使用各自的密钥
2. **CI/CD**：使用环境变量或密钥管理服务
3. **生产环境**：使用专用密钥，定期轮换
4. **版本控制**：只提交加密后的 Token，不提交密钥文件

## 🛠️ 故障排除

### 问题 1: 初始化失败
**症状**：`Failed to load decrypt key` 错误

**解决方案**：
1. 检查密钥文件是否存在
2. 确认文件路径：`demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt`
3. 验证文件内容非空（除注释外）

### 问题 2: 解密失败
**症状**：`Failed to decrypt token` 错误

**解决方案**：
1. 确认加密和解密使用相同的密钥
2. 检查加密 Token 是否完整（Base64 格式）
3. 重新生成加密 Token

### 问题 3: SDK 初始化错误
**症状**：`SDK initialization failed` 错误

**解决方案**：
1. 验证 Client ID 和 Token 是否正确
2. 检查网络连接
3. 确认 TapTap 客户端已安装

### 问题 4: 密钥文件找不到
**症状**：使用默认密钥 `TapTapz9mdoNZSItSxJOvG`

**原因**：插件找不到密钥文件时会使用默认密钥

**解决方案**：
1. 运行密钥生成脚本
2. 或手动创建密钥文件
3. 确保游戏可执行文件能访问该路径

## 📋 命令参考

### PowerShell 命令
```powershell
# 生成密钥
.\generate_secure_key_windows.ps1

# 查看密钥（Windows）
type demo\addons\godot3_taptap\bin\taptap_decrypt_key.txt

# 删除密钥（慎用）
del demo\addons\godot3_taptap\bin\taptap_decrypt_key.txt
```

### Godot 编辑器命令
```
# 生成密钥
File → Run → editor/generate_secure_key_windows.gd

# 加密 Token
File → Run → editor/encrypt_token_tool.gd
```

## 🔍 技术细节

### 加密算法
- **方法**：XOR 加密
- **编码**：Base64
- **密钥长度**：建议 16-32 字节
- **兼容性**：与 Android/iOS 版本相同

### 实现原理
```cpp
// C++ 解密实现（简化版）
std::string decryptToken(const std::string& encryptedToken, const std::string& key) {
    // 1. Base64 解码
    std::vector<uint8_t> encrypted_bytes = base64_decode(encryptedToken);
    
    // 2. XOR 解密
    std::string decrypted;
    for (size_t i = 0; i < encrypted_bytes.size(); i++) {
        char decrypted_byte = encrypted_bytes[i] ^ key[i % key.length()];
        decrypted += decrypted_byte;
    }
    
    return decrypted;
}
```

### 密钥加载顺序
1. 尝试从可执行文件相对路径加载：`addons/godot3_taptap/bin/taptap_decrypt_key.txt`
2. 如果文件不存在，使用默认密钥：`TapTapz9mdoNZSItSxJOvG`

## 📚 相关资源

- [TapTap SDK 文档](https://developer.taptap.cn/docs/sdk/)
- [Android 版本实现参考](https://github.com/GropingChour/godot3_taptap_android_plugin)
- [项目 GitHub 仓库](https://github.com/your-repo/godot3_taptap_windows_plugin)

## ❓ 常见问题

**Q: 为什么要加密 Token？**
A: 防止 Token 泄露，提高安全性。明文 Token 可能被反编译或截获。

**Q: 可以多个项目共享同一个密钥吗？**
A: 不推荐。建议每个项目使用独立密钥，减少泄露风险。

**Q: 密钥可以硬编码在代码中吗？**
A: 不推荐。使用配置文件可以方便地更换密钥，且不会暴露在版本控制中。

**Q: 解密失败会导致游戏崩溃吗？**
A: 不会。插件会返回错误信息，游戏可以优雅地处理初始化失败。

**Q: 支持其他加密算法吗？**
A: 当前版本仅支持 XOR 加密。如需更强的加密，可以扩展 C++ 实现。
