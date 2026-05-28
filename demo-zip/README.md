# ZipArchiver 测试项目

这是一个专门用于测试 `ZipArchiver` GDNative 类的独立项目。

## 功能

测试项目会自动执行以下测试：

1. **单文件压缩/解压** - 测试基本的压缩和解压功能
2. **多文件目录压缩** - 测试包含多个文件的目录压缩
3. **子目录结构** - 测试带子目录的目录压缩
4. **二进制文件完整性** - 验证二进制文件在压缩/解压后保持一致
5. **中文文件名支持** - 测试UTF-8编码的中文文件名
6. **特殊字符文件名** - 测试各种特殊字符
7. **空目录处理** - 测试空目录的处理
8. **大文件压缩** - 测试100KB文件的压缩性能和正确性

## 运行测试

### 方法1: 使用 VS Code 调试

1. 在 VS Code 中打开项目
2. 按 `F5` 或选择调试配置 "Debug ZipArchiver Test (demo-zip)"
3. 查看控制台输出的测试结果

### 方法2: 直接运行 Godot

1. 打开 Godot 编辑器
2. 导入 `demo-zip` 项目
3. 按 `F5` 运行项目
4. 查看输出面板的测试结果

## 测试输出

测试会在控制台输出详细的测试过程和结果，包括：

- 每个测试的名称和状态（✓ PASSED 或 ✗ FAILED）
- 失败测试的详细错误信息
- 压缩/解压性能数据（时间和压缩率）
- 最终的测试统计（总数、通过、失败、成功率）

## 目录结构

```
demo-zip/
├── project.godot           # Godot 项目配置
├── Main.tscn              # 主场景
├── TestZipArchiver.gd     # 测试脚本
├── default_env.tres       # 默认环境
├── icon.png               # 项目图标
└── addons/
    └── godot3_taptap/
        ├── ZipArchiver.gdns             # ZipArchiver 类定义
        └── bin/
            ├── libgodot3taptap.gdnlib   # GDNative 库配置
            ├── libgodot3taptap.dll      # 插件 DLL
            ├── libgodot3taptap.pdb      # 调试符号
            └── taptap_api.dll           # TapTap SDK DLL
```

## 测试数据

测试会在 `user://` 目录下创建以下测试数据：

- `test_data/` - 测试源文件目录
- `test_output/` - 压缩和解压的输出目录

测试完成后会自动清理这些数据。

## 调试

如果需要看到更详细的压缩过程日志，ZipArchiver 已经启用了调试模式：

```gdscript
zip_archiver.setDebugEnabled(true)
```

这会输出：
- UTF-8 编码过程
- 文件路径转换
- 每个文件的压缩状态
- 十六进制字节dump（用于诊断编码问题）

## 性能基准

测试会输出以下性能指标：

- 压缩时间（毫秒）
- 解压时间（毫秒）
- 原始文件大小
- 压缩后大小
- 压缩率（百分比）

## 故障排查

### 测试失败

1. 检查 DLL 文件是否正确部署到 `addons/godot3_taptap/bin/`
2. 确认 `ZipArchiver.gdns` 文件路径正确
3. 查看详细的错误信息和日志

### 编码问题

如果中文文件名测试失败，检查：
- 控制台输出的十六进制字节dump
- UTF-8 编码长度是否匹配
- 是否存在嵌入的null字节

## 开发

要修改测试用例，编辑 `TestZipArchiver.gd` 文件。每个测试都是一个独立的方法，可以轻松添加新测试或修改现有测试。
