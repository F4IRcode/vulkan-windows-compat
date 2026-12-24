#pragma once

#include <string>
#include <vector>

namespace vwc {

enum class BackendKind {
    NativeIcd,
    DznD3D12,
    LavapipeSoftware,
    LegacyWindows,
};

struct BackendCapabilities {
    bool graphics;
    bool compute;
    bool video_encode;
    bool external_memory;
    bool win32_surface;
};

struct BackendInfo {
    BackendKind kind;
    std::string name;
    std::string description;
    BackendCapabilities capabilities;
};

std::vector<BackendInfo> discover_backends();

}  // namespace vwc
