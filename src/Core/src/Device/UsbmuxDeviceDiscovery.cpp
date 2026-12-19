#include "Device/UsbmuxDeviceDiscovery.h"
#include "Device/DeviceIdentity.h"


#include "Device/AppleUsbDiscovery.h"
#include "Transport/Socket.h"

namespace iPhoneMirror::device {
namespace {

void list_devices_from_port(std::uint16_t port,
    std::map<std::string, MuxDeviceRecord, std::less<>>& devices) {
    transport::UsbMuxClient mux(port);
    for (const auto& mux_device : mux.list_devices()) {
        if (!is_apple_mobile_capture_product_id(mux_device.product_id))
            continue;
        if (!mux_device.connection_type.empty() &&
            _stricmp(mux_device.connection_type.c_str(), "USB") != 0)
            continue;
        auto key = DeviceIdentity::canonical_udid(mux_device.serial);
        devices.insert_or_assign(key.empty() ? mux_device.serial : key,
            MuxDeviceRecord{port, mux_device});
    }
}

} // namespace

std::map<std::string, MuxDeviceRecord, std::less<>>
UsbmuxDeviceDiscovery::discover() {
    std::map<std::string, MuxDeviceRecord, std::less<>> devices;
    if (transport::Socket::probe_loopback(27015)) {
        try { list_devices_from_port(27015, devices); } catch (...) {}
    }
    if (transport::Socket::probe_loopback(37015)) {
        try { list_devices_from_port(37015, devices); } catch (...) {}
    }
    return devices;
}

} // namespace iPhoneMirror::device
