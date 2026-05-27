# TapTap Windows 平台密钥生成脚本
# 用于快速生成和保存加密密钥

$separator = "=" * 60
Write-Host $separator -ForegroundColor Cyan
Write-Host "🔑 TapTap Windows 密钥生成工具" -ForegroundColor Yellow
Write-Host $separator -ForegroundColor Cyan
Write-Host ""

# 配置
$KEY_FILE = "demo\addons\godot3_taptap\bin\taptap_decrypt_key.txt"

# 生成随机密钥函数
function Generate-RandomKey {
    # 生成 22 位随机密钥 (TapTap + 16位随机字符)
    $bytes = New-Object byte[] 16
    $rng = [System.Security.Cryptography.RNGCryptoServiceProvider]::Create()
    $rng.GetBytes($bytes)
    
    $base64 = [Convert]::ToBase64String($bytes)
    # 移除特殊字符
    $clean = $base64 -replace '=','' -replace '/','' -replace '\+',''
    $randomPart = $clean.Substring(0, [Math]::Min(16, $clean.Length))
    
    return "TapTap$randomPart"
}

# 生成密钥
$randomKey = Generate-RandomKey
Write-Host "生成的随机密钥: " -NoNewline -ForegroundColor Green
Write-Host $randomKey -ForegroundColor White
Write-Host ""

# 确保目录存在
$keyDir = Split-Path $KEY_FILE -Parent
if (-not (Test-Path $keyDir)) {
    New-Item -ItemType Directory -Path $keyDir -Force | Out-Null
    Write-Host "✓ 创建目录: $keyDir" -ForegroundColor Green
}

# 保存密钥到文件
try {
    $header = @"
# TapTap Windows 平台加密密钥
# 请妥善保管此密钥，不要提交到版本控制系统
# 此文件由 generate_secure_key_windows.ps1 自动生成
# 插件会在运行时从此文件读取密钥用于解密 Client Token
"@
    
    $content = "$header`n$randomKey"
    Set-Content -Path $KEY_FILE -Value $content -Encoding UTF8
    
    Write-Host "✅ 成功！" -ForegroundColor Green
    Write-Host "   密钥文件: " -NoNewline
    Write-Host (Resolve-Path $KEY_FILE).Path -ForegroundColor Cyan
    Write-Host "   密钥值: " -NoNewline
    Write-Host $randomKey -ForegroundColor Yellow
}
catch {
    Write-Host "❌ 保存失败: $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "请手动创建以下文件：" -ForegroundColor Yellow
    Write-Host "   路径: $KEY_FILE"
    Write-Host "   内容: $randomKey"
}

Write-Host ""
Write-Host "🔒 安全提醒:" -ForegroundColor Yellow
Write-Host "• 请妥善保管此密钥，不要泄露"
Write-Host "• 不要将密钥文件提交到公开的版本控制系统"
Write-Host "• 建议在 .gitignore 中添加:"
Write-Host "  - demo/addons/godot3_taptap/bin/taptap_decrypt_key.txt"
Write-Host "• 团队成员需要单独配置各自的密钥"
Write-Host ""
Write-Host "📝 下一步操作:" -ForegroundColor Yellow
Write-Host "1. 运行 Godot 编辑器中的加密工具"
Write-Host "2. 使用新密钥加密 Client Token"
Write-Host "3. 在游戏代码中调用 TapTap.initSdkWithEncryptedToken()"
Write-Host ""
Write-Host "💡 或者使用编辑器脚本:" -ForegroundColor Cyan
Write-Host "   File → Run → 选择 editor/encrypt_token_tool.gd"
Write-Host ""
Write-Host $separator -ForegroundColor Cyan
