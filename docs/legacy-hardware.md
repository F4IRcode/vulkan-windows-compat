# Legacy Intel hardware

The original target for this investigation is a Haswell-era Intel integrated GPU.

## What we need to verify

Before attempting a custom backend, collect:

- exact GPU PCI ID;
- Windows display-driver model and version;
- DirectX feature level;
- Vulkan loader presence;
- Vulkan ICDs visible to the loader;
- supported Vulkan device extensions;
- Quick Sync encode capabilities.

The probe in this repository provides the Vulkan-side inventory. DirectX and WDDM details should be collected with standard Windows diagnostic tools rather than guessed.

## Expected result

A Haswell Windows installation may expose DirectX 11-class functionality without exposing a native Intel Vulkan ICD or the D3D12 baseline required by Mesa `dzn`. In that case:

- `lavapipe` can provide a software Vulkan device;
- a native Vulkan driver would require a new WDDM implementation;
- Vulkan-to-D3D11 translation would be a separate project;
- video encoding and Vulkan rendering should be treated as independent capabilities.

The goal is to measure this accurately on real hardware before committing to a driver architecture.
