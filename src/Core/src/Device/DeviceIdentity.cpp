#include "Device/DeviceIdentity.h"

#include <cctype>

namespace iPhoneMirror::device {

std::string DeviceIdentity::canonical_udid(std::string_view serial) {
    if (serial.size() == 25 && serial[8] == '-') {
        auto compact = std::string(serial.substr(0, 8));
        compact.append(serial.substr(9));
        return canonical_udid(compact);
    }
    if (serial.size() != 24 && serial.size() != 40) return {};
    std::string result;
    for (const auto c : serial) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) return {};
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (result.size() == 24) result.insert(8, 1, '-');
    return result;
}

} // namespace iPhoneMirror::device
