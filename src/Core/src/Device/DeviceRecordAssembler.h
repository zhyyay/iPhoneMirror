#pragma once

#include "Device/DeviceManager.h"
#include "Device/UsbmuxDeviceDiscovery.h"

namespace iPhoneMirror::device {

class DeviceRecordAssembler final {
public:
    [[nodiscard]] static DeviceRecord make_presence_record(const MuxDeviceRecord& source);
    static void apply_cached_metadata(DeviceRecord& target, const DeviceRecord& cached);
};

} // namespace iPhoneMirror::device
