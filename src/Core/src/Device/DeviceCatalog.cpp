#include "Device/DeviceCatalog.h"

#include "Capture/CaptureSession.h"

#include <Windows.h>

#include <algorithm>
#include <cwchar>
#include <utility>

namespace iPhoneMirror::device {

std::string DeviceCatalog::normalized_identity(const wchar_t* udid) {
    if (!udid || !*udid) return {};
    const int input_length = static_cast<int>(std::wcslen(udid));
    const int length = WideCharToMultiByte(CP_UTF8, 0, udid, input_length,
        nullptr, 0, nullptr, nullptr);
    if (length <= 0) return {};
    std::string identity(static_cast<std::size_t>(length), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, udid, input_length, identity.data(),
        length, nullptr, nullptr) <= 0) return {};
    std::transform(identity.begin(), identity.end(), identity.begin(),
        [](unsigned char character) {
            return character >= 'A' && character <= 'Z'
                ? static_cast<char>(character - 'A' + 'a')
                : static_cast<char>(character);
        });
    return identity;
}

std::optional<std::vector<DeviceRecord>> DeviceCatalog::refresh(bool refresh_metadata,
    const std::vector<std::string>& excluded_identities) {
    if (!capture::try_begin_usb_device_discovery()) return std::nullopt;
    struct DiscoveryGuard final {
        ~DiscoveryGuard() { capture::end_usb_device_discovery(); }
    } discovery_guard;

    auto records = manager_.refresh(refresh_metadata, excluded_identities);
    std::scoped_lock lock(metadata_mutex_);
    for (const auto& record : records) {
        const auto identity = normalized_identity(record.udid.c_str());
        if (identity.empty()) continue;
        if (!record.product_type.empty())
            product_types_.insert_or_assign(identity, record.product_type);

        iPhoneMirror::DeviceAppearanceInfo appearance{};
        appearance.struct_size = sizeof(appearance);
        wcsncpy_s(appearance.device_color, record.device_color.c_str(), _TRUNCATE);
        wcsncpy_s(appearance.enclosure_color, record.enclosure_color.c_str(), _TRUNCATE);
        wcsncpy_s(appearance.housing_color, record.housing_color.c_str(), _TRUNCATE);
        appearances_.insert_or_assign(identity, appearance);
    }
    return records;
}

EnvironmentRecord DeviceCatalog::environment() const {
    return manager_.environment();
}

std::wstring DeviceCatalog::product_type_for_udid(const wchar_t* udid) const {
    const auto identity = normalized_identity(udid);
    if (identity.empty()) return {};
    std::scoped_lock lock(metadata_mutex_);
    const auto found = product_types_.find(identity);
    return found == product_types_.end() ? std::wstring{} : found->second;
}

iPhoneMirror::DeviceAppearanceInfo DeviceCatalog::appearance_for_udid(
    const wchar_t* udid) const {
    iPhoneMirror::DeviceAppearanceInfo result{};
    result.struct_size = sizeof(result);
    const auto identity = normalized_identity(udid);
    if (identity.empty()) return result;
    std::scoped_lock lock(metadata_mutex_);
    const auto found = appearances_.find(identity);
    if (found != appearances_.end()) result = found->second;
    return result;
}

} // namespace iPhoneMirror::device
