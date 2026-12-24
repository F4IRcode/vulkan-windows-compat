#include <vulkan/vulkan.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

const char* device_type_name(VkPhysicalDeviceType type) {
    switch (type) {
        case VK_PHYSICAL_DEVICE_TYPE_OTHER:
            return "other";
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            return "integrated";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            return "discrete";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
            return "virtual";
        case VK_PHYSICAL_DEVICE_TYPE_CPU:
            return "cpu";
        default:
            return "unknown";
    }
}

bool has_extension(const std::vector<VkExtensionProperties>& extensions,
                   const char* name) {
    for (const auto& extension : extensions) {
        if (std::string(extension.extensionName) == name) {
            return true;
        }
    }
    return false;
}

std::vector<VkExtensionProperties> enumerate_instance_extensions() {
    uint32_t count = 0;
    if (vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr) !=
        VK_SUCCESS) {
        return {};
    }

    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateInstanceExtensionProperties(nullptr, &count,
                                               extensions.data()) != VK_SUCCESS) {
        return {};
    }

    extensions.resize(count);
    return extensions;
}

std::vector<VkExtensionProperties> enumerate_device_extensions(
    VkPhysicalDevice device) {
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) !=
        VK_SUCCESS) {
        return {};
    }

    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count,
                                             extensions.data()) != VK_SUCCESS) {
        return {};
    }

    extensions.resize(count);
    return extensions;
}

}  // namespace

int main() {
    uint32_t loader_api_version = VK_API_VERSION_1_0;

    auto enumerate_instance_version =
        reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"));

    if (enumerate_instance_version != nullptr) {
        enumerate_instance_version(&loader_api_version);
    }

    std::cout << "vulkan-windows-compat probe\n";
    std::cout << "loader API: " << VK_VERSION_MAJOR(loader_api_version) << "."
              << VK_VERSION_MINOR(loader_api_version) << "."
              << VK_VERSION_PATCH(loader_api_version) << "\n";

    const auto instance_extensions = enumerate_instance_extensions();
    std::cout << "VK_KHR_surface: "
              << (has_extension(instance_extensions, "VK_KHR_surface") ? "yes"
                                                                        : "no")
              << "\n";
    std::cout << "VK_KHR_win32_surface: "
              << (has_extension(instance_extensions, "VK_KHR_win32_surface")
                      ? "yes"
                      : "no")
              << "\n";

    VkApplicationInfo application_info{
        VK_STRUCTURE_TYPE_APPLICATION_INFO,
        nullptr,
        "vulkan-windows-compat probe",
        VK_MAKE_VERSION(0, 1, 0),
        "vulkan-windows-compat",
        VK_MAKE_VERSION(0, 1, 0),
        loader_api_version,
    };

    VkInstanceCreateInfo instance_info{
        VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        nullptr,
        0,
        &application_info,
        0,
        nullptr,
        0,
        nullptr,
    };

    VkInstance instance = VK_NULL_HANDLE;
    const VkResult create_result =
        vkCreateInstance(&instance_info, nullptr, &instance);

    if (create_result != VK_SUCCESS) {
        std::cerr << "vkCreateInstance failed: " << create_result << "\n";
        return 1;
    }

    uint32_t device_count = 0;
    VkResult result =
        vkEnumeratePhysicalDevices(instance, &device_count, nullptr);

    if (result != VK_SUCCESS || device_count == 0) {
        std::cerr << "No Vulkan physical devices were found. Result: " << result
                  << "\n";
        vkDestroyInstance(instance, nullptr);
        return 2;
    }

    std::vector<VkPhysicalDevice> devices(device_count);
    result = vkEnumeratePhysicalDevices(instance, &device_count, devices.data());

    if (result != VK_SUCCESS) {
        std::cerr << "Could not enumerate Vulkan devices. Result: " << result
                  << "\n";
        vkDestroyInstance(instance, nullptr);
        return 3;
    }

    std::cout << "physical devices: " << device_count << "\n\n";

    for (uint32_t index = 0; index < device_count; ++index) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(devices[index], &properties);

        const auto extensions = enumerate_device_extensions(devices[index]);

        std::cout << "[" << index << "] " << properties.deviceName << "\n";
        std::cout << "  vendor ID: 0x" << std::hex << properties.vendorID
                  << std::dec << "\n";
        std::cout << "  device ID: 0x" << std::hex << properties.deviceID
                  << std::dec << "\n";
        std::cout << "  type: " << device_type_name(properties.deviceType)
                  << "\n";
        std::cout << "  API: " << VK_VERSION_MAJOR(properties.apiVersion) << "."
                  << VK_VERSION_MINOR(properties.apiVersion) << "."
                  << VK_VERSION_PATCH(properties.apiVersion) << "\n";

        const char* interesting_extensions[] = {
            "VK_KHR_swapchain",
            "VK_KHR_external_memory",
            "VK_KHR_external_semaphore",
            "VK_KHR_video_queue",
            "VK_KHR_video_encode_queue",
            "VK_KHR_video_encode_h264",
            "VK_KHR_video_encode_h265",
            "VK_KHR_video_encode_av1",
        };

        std::cout << "  extensions:\n";
        for (const char* extension : interesting_extensions) {
            std::cout << "    " << extension << ": "
                      << (has_extension(extensions, extension) ? "yes" : "no")
                      << "\n";
        }
        std::cout << "\n";
    }

    vkDestroyInstance(instance, nullptr);
    return 0;
}
