#pragma once

#include <string>
#include <string_view>

namespace iPhoneMirror::device {

// Normalizes Apple device serials from usbmux and Windows PnP into one UDID.
// Accepts 24/40 hexadecimal characters and the modern 8-16 separated form.
class DeviceIdentity final {
public:
    [[nodiscard]] static std::string canonical_udid(std::string_view serial);
};

} // namespace iPhoneMirror::device
