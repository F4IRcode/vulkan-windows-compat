# Vulkan Windows Compat

A research and engineering project for building an open-source, native Vulkan driver path for Windows, starting with Intel Haswell integrated graphics.

## Project direction

The final target is **native Vulkan**, not Vulkan-to-D3D11 or Vulkan-to-D3D12 translation.

Linux Mesa code cannot be copied directly to Windows because its hardware drivers depend on Linux DRM, kernel ioctls, /dev/dri, and Linux memory/synchronization. Windows uses WDDM, so this project separates reusable Mesa compiler/command-generation code from a new Windows backend.

The practical fallback paths remain useful for testing:

- native vendor Vulkan ICD when already available;
- Mesa dzn for Vulkan over D3D12;
- lavapipe for software Vulkan.

Those are diagnostics and compatibility paths. The long-term target is the native driver described in [docs/native-driver-plan.md](docs/native-driver-plan.md).

## Current status

The repository currently contains:

- a Windows Vulkan device and extension probe;
- a backend capability model;
- a native-driver architecture and implementation plan;
- a Windows GitHub Actions build.

The probe enumerates the Vulkan loader, physical devices, vendor/device IDs, API versions, Win32 surface support, external-memory extensions, and Vulkan Video extensions. It does not modify the installed display driver.

## Build on Windows

Requirements:

- Windows 10 or newer;
- Visual Studio 2022 or another C++20 compiler;
- CMake 3.24 or newer;
- Vulkan SDK.

Then run:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\\build\\Release\\vwc-probe.exe
```

## Native driver architecture

```text
Vulkan application
        |
        v
Windows Vulkan loader
        |
        v
Open-source Vulkan ICD/UMD
        |
        +--> Mesa NIR and Intel shader compiler
        +--> Haswell command generation
        +--> Windows memory and synchronization backend
        |
        v
WDDM KMD or a verified compatible KMD
        |
        v
Intel GPU
```

A complete hardware driver may require both a user-mode driver and a kernel-mode display miniport. The first milestone is deliberately smaller: load an ICD, enumerate the adapter, create a device, submit a no-op command, and only then implement rendering.

## Roadmap

- [x] Create the Windows-focused project boundary.
- [x] Add a Vulkan device and extension probe.
- [x] Document the native driver architecture.
- [x] Add automated Windows builds.
- [ ] Add the native ICD JSON and loader smoke test.
- [ ] Audit Mesa ANV and Intel Haswell code for reusable components.
- [ ] Implement physical-device enumeration in the native ICD.
- [ ] Implement WDDM memory and synchronization.
- [ ] Submit a no-op command buffer.
- [ ] Render a triangle.
- [ ] Present to a Win32 window.
- [ ] Run Vulkan conformance subsets.
- [ ] Benchmark against the native Intel D3D11 driver.

## Important limitation

Older Intel Haswell graphics, such as HD 4400, generally do not have a supported native Intel Vulkan driver on Windows. Hardware acceleration therefore requires a dedicated Windows driver/backend effort; lavapipe can provide compatibility but uses the CPU.

## License

Original code in this repository is MIT licensed. Any Mesa code imported later will retain its original copyright, license, and notices.
