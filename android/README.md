# Android build

PQG has an Android application shell targeting **arm64-v8a**, Android 8.0 (API 26) and newer. The native layer is C++20 and currently creates a Vulkan instance, creates an Android Vulkan surface, and enumerates physical devices.

## Build a debug APK

Requirements:
- JDK 17
- Android SDK platform 35
- Android NDK 27.2.12479018
- CMake 3.22.1
- Gradle 8.9

From the repository root:

```bash
gradle -p android --no-daemon assembleDebug
```

APK output:

```
android/app/build/outputs/apk/debug/app-debug.apk
```

Install on a connected arm64 Android device:

```bash
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
```

## Automated APK

Every push to `main` and every pull request runs the native tests and builds the Android debug APK. The APK is uploaded as the GitHub Actions artifact **PQG-debug-arm64** for 14 days.

## Current milestone and limitations

The current APK is a Vulkan startup/surface smoke test, **not yet the playable 3D game**. It does not have a Vulkan swapchain, graphics pipeline, shaders, terrain mesh, or interactive gameplay. The next renderer milestone is device/queue selection, swapchain creation, a clear/present loop, and then the first generated terrain mesh.
