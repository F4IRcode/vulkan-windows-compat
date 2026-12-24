# Native Windows Vulkan Driver Plan

## Goal

Build an open-source, native Vulkan implementation for selected Intel Haswell integrated GPUs on Windows.

This project is **not** a Vulkan-to-D3D11/D3D12 translation layer. The target is a Vulkan ICD that submits native Intel GPU commands through a Windows-compatible driver path.

## Target hardware and operating system

Initial target:

- Intel Haswell integrated graphics, starting with HD 4400 / GT2;
- x86-64 Windows 10 and Windows 11;
- one physical adapter and one graphics queue;
- windowed Win32 presentation before multi-monitor and advanced display features.

The first feature target should be Vulkan 1.0/1.1 plus only the extensions needed by the tested applications. Supporting modern Vulkan 1.3 features is not an initial requirement.

## Architecture

    Vulkan application
            |
            v
    Windows Vulkan loader
            |
            v
    vwc_icd.dll + ICD JSON
            |
            +--> Vulkan object and command implementation
            +--> NIR/Intel shader compiler reused from Mesa where possible
            +--> Haswell command packet builder
            +--> Windows memory and synchronization backend
            |
            v
    WDDM UMD interface
            |
            v
    Existing compatible KMD or project KMD
            |
            v
    Intel Haswell GPU

Windows graphics drivers are split into a user-mode display driver (UMD) and a kernel-mode display miniport driver (KMD). The KMD is responsible for communicating with the hardware and integrating with Dxgkrnl, while the UMD builds and submits GPU work.

## Reuse from Mesa

The first code audit should identify reusable components:

- NIR shader representation and optimization passes;
- Intel shader compiler and Haswell code generation;
- Intel GPU register and packet definitions;
- image formats, tiling, layouts, and clear-value logic;
- Vulkan object lifetime patterns;
- conformance-oriented tests that do not depend on Linux DRM.

Linux-specific parts must be isolated instead of copied into the Windows path:

- DRM/i915 device discovery;
- GEM buffer-object allocation;
- Linux ioctl submission;
- /dev/dri access;
- Linux sync objects and fences;
- Linux-specific winsys and display integration.

All imported Mesa code must keep its original copyright and license notices.

## Driver layers

### Layer 1: ICD and loader integration

Deliverables:

- vwc_icd.dll;
- vwc_icd.json;
- vkGetInstanceProcAddr and vkGetDeviceProcAddr;
- instance and physical-device enumeration;
- Win32 surface extension entry points;
- correct adapter identification and feature reporting.

At this stage the driver may expose no queues yet. The goal is proving that the Windows Vulkan loader can discover and query the ICD safely.

### Layer 2: Windows adapter and memory backend

Deliverables:

- adapter discovery through the Windows graphics stack;
- device creation and destruction;
- GPU virtual address management;
- allocation and residency handling;
- CPU mapping and cache policy;
- command-buffer allocation;
- timeline and binary synchronization objects;
- device-lost handling and TDR-safe cleanup.

The design must follow WDDM residency and scheduling rules. Vulkan memory objects cannot be implemented as direct equivalents of Linux GEM handles.

### Layer 3: Queue submission

Deliverables:

- one graphics queue;
- command-buffer submission;
- fence completion;
- wait and signal semaphores;
- queue idle;
- reset and device-loss recovery.

The first hardware test should submit a no-op command buffer and verify completion. No rendering should be attempted before this works reliably.

### Layer 4: Minimal rendering

Implement in this order:

1. clear a render target;
2. copy a buffer;
3. copy an image;
4. draw a triangle with a vertex buffer;
5. indexed drawing;
6. uniform buffers and push constants;
7. textures and samplers;
8. depth testing;
9. blending;
10. synchronization between graphics and presentation.

Each step should have a small standalone test and a GPU capture or checksum where possible.

### Layer 5: Win32 presentation

Deliverables:

- VK_KHR_surface;
- VK_KHR_win32_surface;
- swapchain creation;
- present queue;
- resize and occlusion handling;
- device-lost behavior during display changes.

Presentation is intentionally later because it combines Vulkan synchronization, Windows windowing, WDDM allocation rules, and display ownership.

## KMD decision point

There are two possible routes:

### Route A: compatible existing KMD

Investigate whether the existing Intel Windows driver can be paired with an open-source Vulkan UMD through documented WDDM interfaces.

This route is preferable if technically possible, but it cannot assume access to Intel-private interfaces. A Vulkan UMD that depends on undocumented behavior is not a stable project foundation.

### Route B: project KMD

If Route A is not viable, create a minimal WDDM KMD for the supported Haswell PCI IDs.

The KMD would need:

- PnP and power management;
- adapter and engine initialization;
- DMA buffer validation;
- command submission;
- paging buffers;
- interrupts and fence signaling;
- reset and timeout handling;
- memory segments and residency;
- display integration;
- INF installation;
- test signing during development.

The KMD must be developed only after the UMD command stream and memory model are understood. A kernel crash can damage the test system, so all KMD work should be done on a disposable Windows installation or virtualized test machine.

## Testing strategy

### Host-side tests

- ICD JSON discovery;
- instance/device enumeration;
- feature and extension consistency;
- object lifetime;
- command encoding;
- shader compilation;
- API validation-layer runs.

### Hardware tests

- no-op submission;
- buffer clear and copy;
- image clear and copy;
- triangle;
- texture sampling;
- depth and blending;
- swapchain present;
- device reset and TDR recovery.

### Compatibility tests

Start with:

- Vulkan Samples;
- Sascha Willems samples;
- vkcube;
- small Godot/Vulkan test projects.

Only after these pass should the project test commercial games. A game failing does not automatically mean the driver is wrong; the failing Vulkan feature must first be isolated.

## Repository milestones

- [x] Windows project and Vulkan probe.
- [ ] Add native-driver project layout.
- [ ] Add ICD JSON generator and loader smoke test.
- [ ] Add Mesa/ANV source audit notes.
- [ ] Implement physical-device enumeration.
- [ ] Implement device and queue creation.
- [ ] Implement WDDM memory objects.
- [ ] Submit a no-op command buffer.
- [ ] Submit a clear/copy command.
- [ ] Render a triangle.
- [ ] Present to a Win32 window.
- [ ] Run Vulkan conformance subsets.
- [ ] Evaluate performance against Intel's D3D11 driver.

## Definition of success

The first meaningful success is not running a large game. It is:

1. Windows loads the open-source ICD;
2. vulkaninfo sees the Haswell adapter;
3. a test program creates a device and queue;
4. a command buffer executes on the GPU;
5. a triangle is rendered and presented;
6. the result survives repeated runs without TDR or device loss.

Only after that is it meaningful to optimize performance against the native D3D11 driver.
