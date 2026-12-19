#include "Device/LockdownDeviceMetadata.h"

#include "Protocol/Plist.h"
#include "Transport/Socket.h"
#include "Transport/UsbMuxClient.h"
#include "Logging.h"

#include <Windows.h>

#include <array>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace iPhoneMirror::device {
namespace {

std::wstring widen(std::string_view utf8) {
    if (utf8.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), nullptr, 0);
    if (size <= 0) return L"<invalid UTF-8>";
    std::wstring result(static_cast<std::size_t>(size), L'\\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), result.data(), size);
    return result;
}

void append_u32be(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value >> 24U));
    bytes.push_back(static_cast<std::uint8_t>(value >> 16U));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
    bytes.push_back(static_cast<std::uint8_t>(value));
}

std::uint32_t u32be(const std::uint8_t* bytes) noexcept {
    return (static_cast<std::uint32_t>(bytes[0]) << 24U) |
        (static_cast<std::uint32_t>(bytes[1]) << 16U) |
        (static_cast<std::uint32_t>(bytes[2]) << 8U) |
        static_cast<std::uint32_t>(bytes[3]);
}

plist::Value lockdown_exchange(transport::Socket& socket, const plist::Value& request) {
    const std::string xml = plist::to_xml(request);
    std::vector<std::uint8_t> frame;
    frame.reserve(4 + xml.size());
    append_u32be(frame, static_cast<std::uint32_t>(xml.size()));
    frame.insert(frame.end(), xml.begin(), xml.end());
    socket.send_all(frame);
    const auto header = socket.receive_exact(4);
    const auto length = u32be(header.data());
    if (length == 0 || length > 8U * 1024U * 1024U) throw std::runtime_error("invalid lockdownd plist length");
    const auto bytes = socket.receive_exact(length);
    return plist::parse_xml(std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
}

void enrich_from_lockdown(transport::Socket& socket, DeviceRecord& record) {
    const auto response = lockdown_exchange(socket, plist::Value::Dict({
        {"Label", plist::Value::String("iPhoneMirror")},
        {"Request", plist::Value::String("GetValue")},
    }));
    if (const auto* error = response.find("Error")) {
        record.status = L"设备已连接，但 Lockdown 拒绝访问：" + widen(error->string_or());
        return;
    }
    const auto* values = response.find("Value");
    if (!values || values->type != plist::Type::Dictionary) return;

    record.lockdown_accessible = true;
    record.device_color = detail::device_color_token(values->find("DeviceColor"));
    record.enclosure_color = detail::device_color_token(values->find("DeviceEnclosureColor"));
    record.housing_color = detail::device_color_token(values->find("DeviceHousingColor"));
    // Some iOS versions omit these from the unkeyed dictionary. Query each
    // missing housing field while this metadata tunnel is already open.
    for (auto [key, destination] : std::array<std::pair<const char*, std::wstring*>, 2>{{
        {"DeviceEnclosureColor", &record.enclosure_color},
        {"DeviceHousingColor", &record.housing_color}}}) {
        if (!destination->empty()) continue;
        try {
            const auto color = lockdown_exchange(socket, plist::Value::Dict({
                {"Label", plist::Value::String("iPhoneMirror")},
                {"Request", plist::Value::String("GetValue")},
                {"Key", plist::Value::String(key)},
            }));
            if (!color.find("Error")) *destination = detail::device_color_token(color.find("Value"));
        } catch (...) {
            // Optional appearance metadata must not revoke successful discovery.
            break;
        }
    }
    if (const auto* value = values->find("DeviceName")) record.name = widen(value->string_or());
    if (const auto* value = values->find("ProductType")) record.product_type = widen(value->string_or());
    if (const auto* value = values->find("ProductVersion")) record.os_version = widen(value->string_or());
    if (record.name.empty()) record.name = L"iPhone";
}


} // namespace

void LockdownDeviceMetadata::enrich(const MuxDeviceRecord& source,
    DeviceRecord& record) noexcept {
    transport::Socket lockdown;
    try {
        transport::UsbMuxClient mux(source.port);
        lockdown = mux.connect_device(source.device.device_id, 62078);
        try {
            record.pair_record_present =
                mux.has_pair_record(source.device.serial);
            if (record.pair_record_present) {
                record.state = ConnectionState::Paired;
                record.status = L"Paired; verifying the device session";
            } else {
                record.status = L"Waiting for this computer to be trusted";
            }
        } catch (...) {
            // Presence remains useful when pair-record access is unavailable.
        }

        try {
            enrich_from_lockdown(lockdown, record);
            if (record.lockdown_accessible) {
                record.state = ConnectionState::Ready;
                record.status = record.pair_record_present
                    ? L"Connected and paired"
                    : L"Connected; device information is available";
            }
        } catch (...) {
            if (record.pair_record_present)
                record.status = L"Paired; unlock the iPhone and refresh";
        }

        const bool peer_closed =
            lockdown.shutdown_send_and_wait_for_peer_close();
        lockdown.close();
        logging::write_event(peer_closed ? logging::Level::Info :
                logging::Level::Warning,
            "devices", "lockdown_tunnel_close",
            std::format("device_fp={} peer_closed={}",
                logging::fingerprint(source.device.serial), peer_closed));
    } catch (const std::exception& error) {
        lockdown.close();
        logging::write_event(logging::Level::Warning, "devices",
            "metadata_refresh_failed",
            std::format("device_fp={} error={}",
                logging::fingerprint(source.device.serial), error.what()));
    } catch (...) {
        lockdown.close();
        logging::write_event(logging::Level::Warning, "devices",
            "metadata_refresh_failed",
            std::format("device_fp={} error=unknown",
                logging::fingerprint(source.device.serial)));
    }
}

} // namespace iPhoneMirror::device
