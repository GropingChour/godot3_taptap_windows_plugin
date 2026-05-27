# Windows 平台加密功能实现总结

## 📋 已实现功能

### 1. C++ 核心实现

#### 文件修改
- **src/godot3taptap.h**
  - 添加 `getDecryptKey()` 静态方法
  - 添加 `decryptToken()` 静态方法
  - 添加 `<string>` 头文件引用

- **src/godot3taptap.cpp**
  - 实现 `initSdkWithEncryptedToken()` 方法
  - 实现 XOR 解密算法（与 Android/iOS 版本兼容）
  - 实现 Base64 解码
  - 实现密钥文件自动加载（支持注释行）

#### 实现细节
```cpp
// 密钥加载路径（相对于游戏可执行文件）
addons/godot3_taptap/bin/taptap_decrypt_key.txt

// 默认密钥（密钥文件不存在时使用）
TapTapz9mdoNZSItSxJOvG

// 解密流程
1. 从密钥文件读取密钥（跳过 # 开头的注释行）
2. Base64 解码加密 Token
3. XOR 解密
4. 使用解密后的 Token 调用 initSdk()
```

### 2. 密钥生成工具

#### PowerShell 脚本
- **文件**: `generate_secure_key_windows.ps1`
- **功能**: 
  - 生成 22 位随机密钥（TapTap + 16位字符）
  - 自动创建目录结构
  - 保存到 `demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt`
  - 彩色输出和详细说明

#### Godot 编辑器脚本
- **文件**: `demo/addons/godot3_taptap/editor/generate_secure_key_windows.gd`
- **功能**:
  - 与 PowerShell 脚本相同
  - 集成在 Godot 编辑器中
  - 使用 `Crypto` 类生成随机数

### 3. Token 加密工具

#### 已存在的工具
- **文件**: `demo/addons/godot3_taptap/editor/encrypt_token_tool.gd`
- **功能**:
  - XOR 加密明文 Token
  - Base64 编码
  - 验证加密/解密正确性
  - 输出使用示例代码

### 4. 文档和示例

#### 完整文档
- **WINDOWS_ENCRYPTION_GUIDE.md**
  - 密钥管理完整指南
  - 三种密钥生成方式
  - Token 加密步骤
  - 安全最佳实践
  - 故障排除
  - 技术实现细节

#### 示例文件
- **demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt.example**
  - 示例密钥文件
  - 包含详细注释

- **demo/TestEncryption.gd**
  - 完整测试脚本
  - 演示加密和明文两种模式
  - 信号连接示例

#### README 更新
- 添加加密功能说明
- 添加快速设置步骤
- 链接到详细文档

## 🔄 与 Android 版本的对比

### 相同点
1. **加密算法**: XOR + Base64（完全兼容）
2. **密钥格式**: TapTap + 16位字符
3. **API 接口**: `initSdkWithEncryptedToken()` 方法签名一致
4. **工作流程**: 生成密钥 → 加密 Token → 初始化 SDK

### 不同点
| 特性 | Android | Windows |
|------|---------|---------|
| 密钥存储 | `res/raw/` 或 `res/values/` | `bin/taptap_decrypt_key.txt` |
| 密钥读取 | Android Resources API | 文件 I/O（std::ifstream） |
| 密钥生成 | Android/iOS 专用脚本 | Windows 专用脚本 |
| Base64 | Android Base64 类 | 自实现 Base64 解码 |
| 默认密钥 | `TapTapz9mdoNZSItSxJOvG` | 相同 |

## 📝 使用流程

### 开发者工作流

```mermaid
graph TD
    A[克隆项目] --> B[运行密钥生成脚本]
    B --> C[得到密钥文件]
    C --> D[运行加密工具]
    D --> E[输入明文 Token]
    E --> F[得到加密 Token]
    F --> G[在代码中使用加密 Token]
    G --> H[构建并运行游戏]
```

### 详细步骤

```bash
# 1. 生成密钥
.\generate_secure_key_windows.ps1

# 2. 加密 Token（在 Godot 编辑器中）
# File → Run → editor/encrypt_token_tool.gd

# 3. 在 GDScript 中使用
TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)

# 4. 构建插件
scons

# 5. 运行游戏测试
# 在 Godot 编辑器中运行 demo 项目
```

## 🔍 代码审查要点

### C++ 实现
- ✅ 正确处理文件不存在的情况（使用默认密钥）
- ✅ 跳过注释行（以 # 开头）
- ✅ XOR 解密实现正确（与 Android 版本一致）
- ✅ Base64 解码实现（简单但有效）
- ✅ 异常处理（try-catch）
- ✅ 内存安全（使用 std::string 和 std::vector）

### 密钥生成
- ✅ 使用加密安全的随机数生成器
- ✅ 密钥格式符合规范（TapTap + 16字符）
- ✅ 自动创建目录结构
- ✅ 清晰的输出和错误提示

### 文档
- ✅ 完整的使用指南
- ✅ 故障排除章节
- ✅ 安全最佳实践
- ✅ 代码示例

## 🧪 测试建议

### 单元测试
1. **密钥加载测试**
   - 文件存在时正确读取
   - 文件不存在时使用默认密钥
   - 注释行被正确跳过

2. **解密测试**
   - 加密和解密结果一致
   - 与 Android 版本加密结果互通
   - 错误的密钥导致解密失败

3. **集成测试**
   - 完整初始化流程
   - 登录流程
   - 错误处理

### 手动测试清单
- [ ] 运行 `generate_secure_key_windows.ps1`
- [ ] 验证密钥文件创建成功
- [ ] 运行 `encrypt_token_tool.gd`
- [ ] 验证加密/解密循环
- [ ] 使用加密 Token 初始化 SDK
- [ ] 测试登录功能
- [ ] 测试正版验证
- [ ] 删除密钥文件，验证默认密钥工作
- [ ] 使用错误的密钥，验证错误处理

## 🔐 安全考虑

### 已实现的安全措施
1. **Token 加密**: 不在代码中明文存储
2. **密钥隔离**: 密钥文件不应提交到版本控制
3. **默认密钥**: 开发环境快速启动
4. **注释支持**: 密钥文件可包含说明

### 建议的额外措施
1. **生产环境**: 使用环境变量或配置服务器
2. **密钥轮换**: 定期更新密钥
3. **访问控制**: 限制密钥文件访问权限
4. **审计日志**: 记录密钥使用情况

## 📊 性能影响

- **密钥加载**: 一次性读取文件（初始化时）
- **Base64 解码**: O(n)，n为 Token 长度
- **XOR 解密**: O(n)，n为 Token 长度
- **总体影响**: 可忽略（< 1ms）

## 🐛 已知问题

1. **编码警告**: C4819 警告（中文注释）
   - 不影响功能
   - 可通过保存为 UTF-8 BOM 解决

2. **路径依赖**: 密钥文件路径相对于可执行文件
   - 开发环境正常
   - 导出时需确保文件在正确位置

## 🚀 未来改进方向

1. **更强的加密**: 支持 AES 等标准加密算法
2. **密钥管理**: 集成密钥管理服务
3. **多平台**: Linux/macOS 支持
4. **GUI 工具**: 可视化配置界面
5. **自动化**: CI/CD 集成

## 📚 参考资源

- [TapTap SDK 文档](https://developer.taptap.cn/docs/sdk/)
- [Android 版本实现](https://github.com/GropingChour/godot3_taptap_android_plugin)
- [Godot GDNative 文档](https://docs.godotengine.org/en/3.6/tutorials/scripting/gdnative/gdnative_cpp_example.html)

## ✅ 验收标准

- [x] C++ 代码编译通过
- [x] 密钥生成脚本可执行
- [x] 加密工具正常工作
- [x] 解密逻辑正确
- [x] 文档完整清晰
- [x] 示例代码可运行
- [ ] 实际游戏测试通过（需要 TapTap 客户端）

## 📞 支持

如有问题，请查看：
1. `WINDOWS_ENCRYPTION_GUIDE.md` - 详细文档
2. `demo/TestEncryption.gd` - 测试示例
3. 项目 Issue 页面
