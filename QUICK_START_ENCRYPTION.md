# Windows 平台 Token 加密 - 快速开始

## 🚀 三步完成配置

### 第 1 步：生成密钥

在项目根目录打开 PowerShell：

```powershell
.\generate_key.ps1
```

**预期输出**：
```
============================================================
TapTap Windows Key Generator
============================================================

Generated key: TapTapQ4afqpo5yT9CvPI8

Success!
   Key file: G:\...\demo\addons\godot3_taptap\bin\taptap_decrypt_key.txt
   Key value: TapTapQ4afqpo5yT9CvPI8
```

### 第 2 步：加密 Client Token

1. 在 Godot 编辑器中打开：`demo/addons/godot3_taptap/editor/encrypt_token_tool.gd`
2. 修改两个常量：
   ```gdscript
   const PLAIN_TOKEN = "你的TapTap Client Token"  # 从开发者中心获取
   const ENCRYPTION_KEY = "TapTapQ4afqpo5yT9CvPI8"  # 步骤1生成的密钥
   ```
3. 运行脚本：`File → Run (Ctrl+Shift+X)`
4. 复制输出中的加密 Token（类似：`SGFwcHlFbmNvZGluZw==...`）

### 第 3 步：在游戏中使用

在你的游戏脚本中：

```gdscript
extends Node

const CLIENT_ID = "wpyjvbc5f2jnqqlgfr"  # 你的 TapTap Client ID
const ENCRYPTED_TOKEN = "SGFwcHlFbmNvZGluZw==..."  # 步骤2获取的加密Token

func _ready():
    # 连接信号
    TapTap.connect("onLoginSuccess", self, "_on_login_success")
    TapTap.connect("onLoginFail", self, "_on_login_fail")
    
    # 使用加密Token初始化
    TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)

func _on_login_success():
    print("✅ 登录成功")

func _on_login_fail(message: String):
    print("❌ 登录失败: ", message)
```

## 🎯 完成！

现在你的 TapTap Client Token 已经加密保护，可以安全地提交到版本控制系统。

## 📝 重要提醒

### ✅ 应该提交的文件
- `demo/Main.tscn` - 你的游戏场景
- `demo/YourScript.gd` - 包含加密Token的脚本
- `demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt.example` - 示例文件

### ❌ 不应该提交的文件
- `demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt` - **密钥文件（重要！）**
- `demo/addons/godot3_taptap/editor/encrypt_token_tool.gd` - 包含明文Token的工具脚本

### 🔒 .gitignore 已配置
项目的 `.gitignore` 已自动配置忽略密钥文件，但请再次确认：

```bash
# 查看当前 git 状态
git status

# 确保没有看到 taptap_decrypt_key.txt
```

## 🆘 常见问题

### Q: 密钥文件丢失怎么办？
**A**: 重新运行 `.\generate_key.ps1` 生成新密钥，然后重新加密 Token。

### Q: 团队其他成员如何配置？
**A**: 每个成员独立运行 `.\generate_key.ps1`，使用各自的密钥加密 Token。

### Q: 提示"Failed to load decrypt key"？
**A**: 检查文件是否存在：`demo\addons\godot3_taptap\bin\taptap_decrypt_key.txt`

### Q: 提示"Failed to decrypt token"？
**A**: 加密和解密使用的密钥不一致，重新加密 Token。

### Q: 可以使用明文 Token 吗？
**A**: 可以，但不推荐：
```gdscript
TapTap.initSdk(CLIENT_ID, "明文Token", true, false)
```

## 📚 更多信息

- [完整文档](WINDOWS_ENCRYPTION_GUIDE.md)
- [实现细节](IMPLEMENTATION_SUMMARY.md)
- [完成报告](COMPLETION_REPORT.md)
- [Android版本参考](https://github.com/GropingChour/godot3_taptap_android_plugin)

## 🎉 祝游戏开发顺利！

有问题？查看 [故障排除章节](WINDOWS_ENCRYPTION_GUIDE.md#-故障排除) 或提交 Issue。
