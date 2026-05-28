# Godot 3.x TapTap SDK GDNative Plugin - AI Coding Guide

## Project Overview

This is a **Godot 3.x GDNative C++ plugin** that wraps the TapTap SDK for Windows. The plugin exposes TapTap functionality (login, license checks, DLC, IAP, cloud saves) to GDScript through a singleton pattern.

## Architecture

### Core Components

1. **TapTap Singleton** (`src/taptap.h/cpp`)
   - Single global instance accessible from GDScript as `TapTap`
   - 25 public methods (including `onUpdate` and `shutdown` for SDK lifecycle), 22 signals for async callback communication
   - Static callback handlers convert C++ SDK callbacks to Godot signals
   - Must be registered with `singleton=true` in `.gdnlib` file
   - **SDK Lifecycle**: `onUpdate()` must be called every frame (via `_process`), `shutdown()` called in `_exit_tree()`

2. **GDNative Registration** (`src/gdlibrary.cpp`)
   - Entry points: `godot_gdnative_init`, `godot_nativescript_init`, `godot_gdnative_singleton`
   - Only registers TapTap class - no other classes should be added here
   - Singleton lifecycle managed by Godot engine, not manual instantiation

3. **SDK Integration** (`sdk/`)
   - External TapTap SDK: `taptap_api.lib` (link-time), `taptap_api.dll` (runtime)
   - Headers: `taptap_api.h`, `taptap_cloudsave.h`
   - DLL must be in same directory as plugin DLL at runtime

### Data Flow Pattern

```
GDScript → TapTap singleton methods → C++ SDK calls → Static callbacks → Godot signals → GDScript handlers
```

Example: `TapTap.login()` → `TapLogin()` SDK → `OnAuthorizeFinished()` → `emit_signal("login_success")` → GDScript `_on_login_success()`

## Build System (SCons)

### Critical Build Commands

```bash
scons                    # Incremental build
scons -c                 # Clean build artifacts
scons -c ; scons         # Full rebuild (recommended after changing headers)
```

### Post-Build Automation (in `SConstruct`)

The build automatically:
1. **Copies SDK DLL**: `sdk/taptap_api.dll` → `demo/addons/godot3_taptap/bin/`
2. **Generates `compile_commands.json`**: For clangd/IntelliSense support

Post-build functions at lines ~425-470:
- `copy_sdk_dll()`: Handles DLL deployment
- `generate_compile_commands()`: Creates clangd configuration

**DO NOT** manually copy DLLs - the build handles this automatically.

### Compiler Flags

- Platform: Windows MSVC only (x86_64-pc-windows-msvc)
- Standard: C++17
- **Never use**: `-fPIC`, `-Wall`, `-Wextra` (GCC/Clang flags, incompatible with MSVC)
- Required libs: `taptap_api.lib`, `Shell32.lib`
- Include paths: `godot-cpp/include`, `godot-cpp/godot-headers`, `src/`, `sdk/`

## Development Conventions

### Adding New SDK Methods

1. **Declare in `src/taptap.h`**: Public method + corresponding signal
2. **Register in `src/taptap.cpp`**:
   ```cpp
   register_method("method_name", &TapTap::method_name);
   register_signal<TapTap>("signal_name", "param1", GODOT_VARIANT_TYPE_STRING, ...);
   ```
3. **Implement callback handler**: Static method that calls `emit_signal()`
4. **Bind callback to SDK**: In method implementation, pass static callback to SDK

### Signal Pattern

All async operations use signals. Always pair:
- Success signal: `operation_success`
- Failure signal: `operation_failed` (includes `error_code`, `error_msg`)

Example from `src/taptap.cpp`:
```cpp
void TapTap::login(bool useProfile, bool useFriends) {
    TapLogin(useProfile, useFriends, OnAuthorizeFinished, this);
}

void TapTap::OnAuthorizeFinished(TapEventID eventID, void* data) {
    TapTap* instance = static_cast<TapTap*>(data);
    if (eventID == TAP_LOGIN_SUCCESS) {
        instance->emit_signal("login_success", user_id, user_name);
    } else {
        instance->emit_signal("login_failed", error_code, error_msg);
    }
}
```

### File Naming & Organization

- **DO**: Use `snake_case` for methods/functions in C++
- **DO**: Use descriptive signal names: `check_license_success`, not `license_ok`
- **DON'T**: Create new example classes (gdexample was removed - no examples in production code)
- **Src structure**: Only `taptap.h/cpp` + `gdlibrary.cpp` - keep it minimal

## Testing

### Demo Project (`demo/`)

- Main scene: `demo/Main.tscn` with `TestTapTap.gd` script
- Test UI: Buttons for init/login/license/DLC with log output panel
- Singleton access: `var taptap = TapTap` (global, no instantiation)
- All UI text: English only (no Chinese font available)

### Debugging

1. Build with debug symbols: `scons` (uses `/Z7` MSVC flag automatically)
2. Attach Visual Studio debugger to Godot process
3. Check callback execution in static methods
4. Verify signal emission: Add prints in callback handlers

## Common Pitfalls

1. **Singleton not loaded**: Ensure `.gdnlib` has `singleton=true` AND Godot Project Settings → AutoLoad enabled
2. **DLL not found**: Post-build should copy `taptap_api.dll` - check build output for "✓ Copied taptap_api.dll"
3. **Callback crashes**: Always validate `data` pointer in static callbacks before casting
4. **Signal not received**: Check signal registration in `_register_methods()` - must match exact name
5. **Clangd errors**: If seeing `-fPIC` errors, rebuild to regenerate `compile_commands.json`
6. **SDK not receiving callbacks**: Ensure `onUpdate()` is called every frame in `_process()` (Windows only)
7. **Resource leak on exit**: Always call `shutdown()` in `_exit_tree()` to clean up SDK resources

## Quick Reference

| Task | Command/Location |
|------|------------------|
| Build plugin | `scons` in project root |
| Clean rebuild | `scons -c ; scons` |
| Register new method | `src/taptap.cpp` → `_register_methods()` |
| Add signal | Same location + emit in callback |
| Test changes | Run `demo/Main.tscn` in Godot editor |
| Check DLL deps | `.gdnlib` → `[dependencies]` section |
| View all signals | `src/taptap.cpp` lines 20-62 |
| SDK documentation | Headers in `sdk/taptap_*.h` |

## Files to Never Modify

- `godot-cpp/` - Submodule, managed separately
- `demo/addons/godot3_taptap/bin/*.dll` - Generated by build
- `compile_commands.json` - Generated by build
- `.sconsign.dblite` - SCons cache

## External Dependencies

- **godot-cpp**: Git submodule, C++ bindings for GDNative
- **TapTap SDK**: Proprietary SDK in `sdk/`, Windows-only binary
- **Build tools**: Python 3, SCons, MSVC (Visual Studio 2019+)
