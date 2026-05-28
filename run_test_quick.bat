@echo off
echo 运行快速测试...
"E:\Program Files\Godot\Godot_v3_6_2-stable_win64_exe\Godot_v3.6.2-stable_win64.exe" --path demo-zip --no-window > test_output.log 2>&1
type test_output.log
echo.
echo 完成！查看 test_output.log
