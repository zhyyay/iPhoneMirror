#include "Device/DeviceRecordAssembler.h"

#include <Windows.h>

namespace iPhoneMirror::device {
namespace {
std::wstring widen(std::string_view utf8) {
    if (utf8.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), nullptr, 0);
    if (size <= 0) return L"<invalid UTF-8>";
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), result.data(), size);
    return result;
}

DeviceRecord make_presence_record(const MuxDeviceRecord& source) {
    DeviceRecord record;
    record.device_id = source.device.device_id;
    record.mux_port = source.port;
    record.usb_connected = true;
    record.state = ConnectionState::Connected;
    const auto udid = detail::canonical_device_udid(source.device.serial);
    record.udid = widen(udid.empty() ? source.device.serial : udid);
    record.connection_type = widen(source.device.connection_type.empty()
        ? "USB" : source.device.connection_type);
    record.name = L"iPhone";
    record.status = L"USB connected";
    return record;
}

void apply_cached_metadata(DeviceRecord& target, const DeviceRecord& cached) {
    target.pair_record_present = cached.pair_record_present;
    target.lockdown_accessible = cached.lockdown_accessible;
    target.state = cached.state;
    detail::preserve_cached_device_display_metadata(target, cached);
    target.status = cached.status;
}

} // namespace

DeviceRecord DeviceRecordAssembler::make_presence_record(const MuxDeviceRecord& source) {
    DeviceRecord record;
    record.device_id = source.device.device_id;
    record.mux_port = source.port;
    record.usb_connected = true;
    record.state = ConnectionState::Connected;
    const auto udid = detail::canonical_device_udid(source.device.serial);
    record.udid = widen(udid.empty() ? source.device.serial : udid);
    record.connection_type = widen(source.device.connection_type.empty()
        ? "USB" : source.device.connection_type);
    record.name = L"iPhone";
    record.status = L"USB connected";
    return record;
}

void DeviceRecordAssembler::apply_cached_metadata(DeviceRecord& target, const DeviceRecord& cached) {
    target.pair_record_present = cached.pair_record_present;
    target.lockdown_accessible = cached.lockdown_accessible;
    target.state = cached.state;
    detail::preserve_cached_device_display_metadata(target, cached);
    target.status = cached.status;
}

} // namespace iPhoneMirror::device
