# Architecture

## The problem

A Linux Vulkan driver is not only a collection of Vulkan entry points. Mesa's hardware drivers are coupled to the operating system's GPU interface.

For an Intel hardware driver, the Linux path normally involves:

- the Vulkan loader and ICD interface;
- Mesa's compiler and command-building code;
- Linux DRM and the `i915`/other kernel driver;
- GEM/BO memory management;
- Linux synchronization primitives;
- device-file and ioctl based command submission.

Windows uses WDDM, DXGI, Direct3D, NT synchronization, and a different memory-management contract. A Linux ICD cannot be copied to Windows as a DLL and expected to work.

## Practical layers

### 1. Existing native ICD

If Intel, AMD, or NVIDIA supplies a Windows Vulkan driver, use it directly. This is the most complete and reliable path.

### 2. Mesa dzn

Mesa's `dzn` driver implements Vulkan on top of Direct3D 12. It is a translation path, not a direct port of ANV or RADV. It is the first hardware-accelerated compatibility target for Windows.

### 3. lavapipe

Mesa's `lavapipe` implements Vulkan in software using LLVM. It is useful for validation, CI, and devices without a usable hardware backend, but it is not a replacement for GPU acceleration.

### 4. Native WDDM ICD

A native legacy-hardware driver would need a Windows-facing backend for:

- adapter discovery;
- command submission;
- memory objects;
- synchronization;
- queue and fence management;
- Win32 surface presentation;
- device loss and reset handling.

This is a driver project, not a normal application port.

## Initial implementation boundary

The repository deliberately keeps the first executable independent from kernel-driver code. `vwc-probe` reports what the installed Windows Vulkan stack exposes. Future backends can use this information without making unsupported assumptions about the GPU.
