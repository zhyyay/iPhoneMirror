#pragma once

#include "Device/DeviceManager.h"

namespace iPhoneMirror::device {

// Collects read-only Windows Apple USB service, mux and backend diagnostics.
// It does not enumerate capture sessions or open a phone USB handle.
class UsbEnvironmentProbe final {
public:
    [[nodiscard]] static EnvironmentRecord collect();
};

} // namespace iPhoneMirror::device
