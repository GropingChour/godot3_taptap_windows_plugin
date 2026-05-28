@echo off
REM ========================================
REM ZipArchiver 自动测试批处理
REM ========================================

echo [1/4] 清理并编译 GDNative 插件...
scons -c
if %errorlevel% neq 0 (
    echo 清理失败！
    exit /b %errorlevel%
)

scons platform=windows target=debug bits=64
if %errorlevel% neq 0 (
    echo 编译失败！
    exit /b %errorlevel%
)

echo.
echo [2/4] 部署 DLL 到测试项目...
powershell -Command "Copy-Item -Path 'demo/addons/godot3_taptap/bin/*.dll' -Destination 'demo-zip/addons/godot3_taptap/bin/' -Force; Copy-Item -Path 'demo/addons/godot3_taptap/bin/*.pdb' -Destination 'demo-zip/addons/godot3_taptap/bin/' -Force -ErrorAction SilentlyContinue"
if %errorlevel% neq 0 (
    echo 部署失败！
    exit /b %errorlevel%
)
echo 部署成功
echo.

echo [3/4] 运行 ZipArchiver 测试（无窗口模式）...
"E:\Program Files\Godot\Godot_v3_6_2-stable_win64_exe\Godot_v3.6.2-stable_win64.exe" --path demo-zip --no-window
set TEST_RESULT=%errorlevel%

echo.
echo [4/4] 测试结果:
if %TEST_RESULT% equ 0 (
    echo ========================================
    echo    测试全部通过！
    echo ========================================
) else (
    echo ========================================
    echo    测试失败！退出码: %TEST_RESULT%
    echo ========================================
)

exit /b %TEST_RESULT%
