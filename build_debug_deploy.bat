@echo off
setlocal

echo ========================================
echo Building GDNative Plugin (Debug Mode)
echo ========================================
echo.

REM Build debug version
scons platform=windows target=debug bits=64

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] Build failed with exit code %ERRORLEVEL%
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo ========================================
echo Build Successful! Deploying to Production...
echo ========================================
echo.

REM Copy DLL to production project
powershell -Command "Copy-Item -Path 'demo/addons/godot3_taptap/bin/libgodot3taptap.dll' -Destination 'G:/Workspace/Godot/bpb_steam/bpb_mirror/addons/godot3_taptap/bin/' -Force"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to copy DLL
    pause
    exit /b %ERRORLEVEL%
)
echo [OK] Copied libgodot3taptap.dll

REM Copy PDB (debug symbols)
powershell -Command "Copy-Item -Path 'demo/addons/godot3_taptap/bin/libgodot3taptap.pdb' -Destination 'G:/Workspace/Godot/bpb_steam/bpb_mirror/addons/godot3_taptap/bin/' -Force -ErrorAction SilentlyContinue"
echo [OK] Copied libgodot3taptap.pdb

REM Copy TapTap SDK DLL
powershell -Command "Copy-Item -Path 'demo/addons/godot3_taptap/bin/taptap_api.dll' -Destination 'G:/Workspace/Godot/bpb_steam/bpb_mirror/addons/godot3_taptap/bin/' -Force -ErrorAction SilentlyContinue"
echo [OK] Copied taptap_api.dll

echo.
echo ========================================
echo Deployment Complete!
echo ========================================
echo.
echo Files deployed to:
echo   G:/Workspace/Godot/bpb_steam/bpb_mirror/addons/godot3_taptap/bin/
echo.
echo NOTE: Debug build includes symbols for debugging
echo.

pause
