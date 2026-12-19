#pragma once

#include "Device/DeviceManager.h"

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace iPhoneMirror::device {

// Owns USB discovery and the metadata cache associated with discovered USB
// devices. CoreApi consumes this boundary without managing USB internals.
class DeviceCatalog final {
public:
    // Returns nullopt when USB configuration is being switched and discovery
    // must be deferred; the USB discovery gate is owned by this boundary.
    [[nodiscard]] std::optional<std::vector<DeviceRecord>> refresh(
        bool refresh_metadata = false,
        const std::vector<std::string>& excluded_identities = {});

    [[nodiscard]] EnvironmentRecord environment() const;

    [[nodiscard]] std::wstring product_type_for_udid(const wchar_t* udid) const;

    [[nodiscard]] iPhoneMirror::DeviceAppearanceInfo appearance_for_udid(
        const wchar_t* udid) const;

private:
    [[nodiscard]] static std::string normalized_identity(const wchar_t* udid);

    DeviceManager manager_;
    mutable std::mutex metadata_mutex_;
    std::unordered_map<std::string, std::wstring> product_types_;
    std::unordered_map<std::string, iPhoneMirror::DeviceAppearanceInfo> appearances_;
};

} // namespace iPhoneMirror::device
