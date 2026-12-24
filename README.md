# Vulkan Windows Compat

A research and engineering project for making Vulkan applications work on Windows through reusable and replaceable backends.

## What this project is

This project does **not** pretend that Linux's Intel Vulkan driver can be copied directly to Windows. Linux Mesa drivers depend on DRM, kernel ioctls, `/dev/dri`, and the Linux GPU memory/synchronization model. Windows uses WDDM.

The project therefore starts with a practical layered design:

- detect and use an existing native Windows Vulkan ICD when available;
- support Mesa's `dzn` Vulkan-over-D3D12 backend where the GPU supports D3D12;
- support `lavapipe` as a software fallback;
- provide diagnostics for Vulkan features and extensions;
- keep a future legacy-hardware backend boundary for devices that need a custom implementation.

## Current status

The first milestone is a Windows Vulkan probe. It enumerates:

- Vulkan loader and instance version;
- physical devices;
- vendor/device IDs;
- device types;
- supported API versions;
- Windows surface support;
- Vulkan Video encode extensions;
- external-memory and synchronization extensions.

This is intentionally small and testable. It gives us reliable information about what a Windows machine can actually expose before attempting a compatibility backend.

## Build on Windows

Requirements:

- Windows 10 or newer;
- Visual Studio 2022 or another C++20 compiler;
- CMake 3.24 or newer;
- Vulkan SDK.

Then:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.uildReleasewc-probe.exe
```

The probe uses the installed Vulkan loader and does not modify system drivers.

## Architecture

```text
Vulkan application
        |
        v
Vulkan loader / ICD selection
        |
        +--> Native vendor ICD
        +--> Mesa dzn (Vulkan -> D3D12)
        +--> lavapipe (CPU fallback)
        +--> future legacy backend
```

A true native port of Mesa ANV would require a WDDM user-mode driver and a compatible kernel-mode driver. That is a much larger project than an application-level compatibility layer.

## Roadmap

- [x] Create a Windows-focused project boundary.
- [x] Add a Vulkan device and extension probe.
- [ ] Add automated Windows builds.
- [ ] Detect and document `dzn` and `lavapipe` deployment.
- [ ] Add a backend capability model.
- [ ] Add a minimal Vulkan-to-D3D12 compatibility experiment.
- [ ] Investigate legacy Intel hardware separately.
- [ ] Only consider a native WDDM ICD after the translation path is measured.

## Important limitation

Older Intel Haswell graphics, such as HD 4400, generally do not have a supported native Intel Vulkan driver on Windows and do not expose the D3D12 baseline needed by `dzn`. This project can diagnose that situation and use software Vulkan, but hardware acceleration on that exact device would require a dedicated driver/backend effort.

## License

MIT for the original code in this repository. Mesa code, if imported later, will retain its original license and notices.
