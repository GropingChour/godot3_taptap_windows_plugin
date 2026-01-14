# TapTap SDK GDNative Plugin for Godot 3.x

A Windows-only GDNative C++ plugin that wraps the TapTap SDK for Godot 3.x, providing seamless integration of TapTap services including login, license verification, DLC management, IAP, and cloud saves.

English | [简体中文](README.zh-CN.md)

## Features

- 🔐 **TapTap Login** - User authentication via TapTap account
- ✅ **License Verification** - Game copyright validation
- 🎮 **DLC Management** - DLC product query and purchase
- 💰 **In-App Purchases** - Complete IAP payment flow
- 📜 **Compliance** - Anti-addiction system integration
- ☁️ **Cloud Save** - Cross-device save synchronization

## Project Structure

```
├── src/                          # C++ source files
│   ├── taptap.h/cpp              # TapTap singleton wrapper (23 methods, 22 signals)
│   └── gdlibrary.cpp             # GDNative registration
├── sdk/                          # TapTap SDK (Windows only)
│   ├── taptap_api.h              # SDK headers
│   ├── taptap_cloudsave.h
│   ├── taptap_api.dll            # Runtime library
│   └── taptap_api.lib            # Import library
├── demo/                         # Demo project with test UI
│   ├── Main.tscn                 # Test scene
│   ├── TestTapTap.gd             # Test script
│   └── addons/godot3_taptap/     # Plugin files
└── SConstruct                    # Build configuration
```

## Requirements

- **Platform**: Windows 10/11 (x64)
- **Godot**: 3.6+
- **Build Tools**:
  - Python 3.x
  - SCons
  - MSVC (Visual Studio 2019+)
  - Git (for godot-cpp submodule)

## Quick Start

### 1. Clone Repository

```bash
git clone <repository-url>
cd godot3_taptap_windows_plugin
git submodule update --init --recursive
```

### 2. Build

```bash
# Build godot-cpp first
cd godot-cpp
scons platform=windows bits=64 target=release generate_bindings=yes -j4
cd ..

# Build plugin
scons
```

The build automatically:
- Compiles plugin DLL
- Copies SDK DLL to output directory
- Generates `compile_commands.json` for IDE support

**Build Output**: `demo/addons/godot3_taptap/bin/libgodot3taptap.dll`

### 3. Setup in Godot Editor

1. Open `demo/` folder as Godot project
2. Navigate to `res://addons/godot3_taptap/bin/libgodot3taptap.gdnlib`
3. In Inspector, check the **Singleton** checkbox ☑️
4. Save and restart editor

### 4. Verify Installation

```gdscript
func _ready():
    if Engine.has_singleton("TapTap"):
        print("✓ TapTap loaded successfully")
    else:
        print("✗ Failed to load TapTap singleton")
```

## Usage

### Basic Initialization

```gdscript
extends Node

func _ready():
    # Connect signals
    TapTap.connect("sdk_initialized", self, "_on_sdk_initialized")
    TapTap.connect("login_success", self, "_on_login_success")
    TapTap.connect("login_failed", self, "_on_login_failed")
    
    # Initialize SDK
    var client_id = "your_taptap_client_id"
    var client_token = "your_client_token"
    TapTap.initSdk(client_id, client_token, true, false)

func _on_sdk_initialized():
    print("SDK initialized, ready to use")
    TapTap.login(true, false)

func _on_login_success(user_id, user_name):
    print("Login successful: ", user_name)

func _on_login_failed(error_code, error_msg):
    print("Login failed: ", error_msg)
```

### Available Methods

**SDK Initialization**
- `initSdk(clientId, clientToken, enableLog, withIAP)` - Initialize with plain token
- `initSdkWithEncryptedToken(clientId, encryptedToken, enableLog, withIAP)` - Initialize with encrypted token (recommended)

**Authentication**
- `login(useProfile, useFriends)`
- `isLogin() -> bool`
- `getUserProfile() -> String` (JSON)
- `logout()`
- `logoutThenRestart()`

**License & DLC**
- `checkLicense(forceCheck)`
- `queryDLC(skuIds: Array)`
- `purchaseDLC(skuId: String)`

**Cloud Save**
- `uploadCloudSave(saveData: String)`
- `downloadCloudSave()`
- `deleteCloudSave()`

**IAP**
- `queryProduct(skuIds: Array)`
- `purchaseProduct(skuId: String)`
- `finishPurchase(purchaseToken: String)`

## 🔐 Token Encryption (Recommended)

For enhanced security, use encrypted Client Token instead of plain text.

### Quick Setup

**Step 1: Generate Key**
```powershell
# Run in project root
.\generate_secure_key_windows.ps1
```

**Step 2: Encrypt Token**
```
File → Run (Ctrl+Shift+X) → Select editor/encrypt_token_tool.gd
```

**Step 3: Use Encrypted Token**
```gdscript
const CLIENT_ID = "your_client_id"
const ENCRYPTED_TOKEN = "encrypted_token_from_tool"

func _ready():
    TapTap.initSdkWithEncryptedToken(CLIENT_ID, ENCRYPTED_TOKEN, true, false)
```

See [WINDOWS_ENCRYPTION_GUIDE.md](WINDOWS_ENCRYPTION_GUIDE.md) for detailed instructions.

### Signal Reference

All operations are async and emit signals:

| Operation | Success Signal | Failure Signal |
|-----------|---------------|----------------|
| SDK Init | `sdk_initialized` | - |
| Login | `login_success(user_id, user_name)` | `login_failed(code, msg)` |
| License | `check_license_success(is_valid)` | `check_license_failed(code, msg)` |
| DLC Query | `query_dlc_success(dlc_data)` | `query_dlc_failed(code, msg)` |
| DLC Purchase | `purchase_dlc_success(order_id)` | `purchase_dlc_failed(code, msg)` |
| Cloud Save | `cloud_save_success(data)` | `cloud_save_failed(code, msg)` |
| IAP Query | `query_product_success(products)` | `query_product_failed(code, msg)` |
| IAP Purchase | `purchase_success(order_id)` | `purchase_failed(code, msg)` |

## Development

### Build Commands

```bash
scons                    # Incremental build
scons -c                 # Clean artifacts
scons -c ; scons         # Full rebuild (recommended after header changes)
```

### Adding New SDK Methods

1. Declare method in `src/taptap.h`
2. Register in `src/taptap.cpp::_register_methods()`:
   ```cpp
   register_method("method_name", &TapTap::method_name);
   register_signal<TapTap>("signal_name", "param1", GODOT_VARIANT_TYPE_STRING);
   ```
3. Implement static callback handler
4. Call SDK function with callback

### Debugging

- Build includes debug symbols (`/Z7` flag)
- Attach Visual Studio debugger to Godot process
- Add prints in callback handlers to verify signal emission

## Project Architecture

### Singleton Pattern

The plugin uses a singleton pattern accessible globally as `TapTap`:

```
GDScript → TapTap methods → C++ SDK → Static callbacks → Godot signals → GDScript handlers
```

Example: `TapTap.login()` → `TapLogin()` → `OnAuthorizeFinished()` → `emit_signal("login_success")`

### File Organization

- **src/taptap.h** - Class definition with 23 public methods
- **src/taptap.cpp** - Implementation with 22 signal registrations
- **src/gdlibrary.cpp** - GDNative entry points (minimal, only registers TapTap)
- **SConstruct** - Build script with automated post-build actions

## Troubleshooting

**Singleton not loading**
- Verify `singleton=true` in `.gdnlib` file
- Check Godot Project Settings → AutoLoad
- Restart Godot editor after changes

**DLL not found**
- Build automatically copies `taptap_api.dll` to bin directory
- Check build output for "✓ Copied taptap_api.dll"
- Verify both DLLs exist in `demo/addons/godot3_taptap/bin/`

**Signals not received**
- Ensure exact signal name match in `connect()` call
- Check registration in `_register_methods()`
- Verify callback is being triggered (add prints)

**Clangd/IDE errors**
- Rebuild to regenerate `compile_commands.json`
- Check `.clangd` configuration doesn't have incompatible flags (`-fPIC`)

## Dependencies

- **godot-cpp** - Git submodule, C++ bindings for GDNative
- **TapTap SDK** - Proprietary Windows binary (included in `sdk/`)
- **Build Tools** - Python 3, SCons, MSVC 2019+

## License

See LICENSE file for details.

## Contributing

See [`.github/copilot-instructions.md`](.github/copilot-instructions.md) for development guidelines.

## Support

- Check demo project in `demo/` for working examples
- Review test scene `Main.tscn` for UI integration patterns
- See signal handler implementations in `TestTapTap.gd`
