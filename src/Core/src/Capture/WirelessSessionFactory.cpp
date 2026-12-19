#include "Capture/WirelessSessionFactory.h"

#include "Capture/WirelessCaptureSession.h"

#include <utility>

namespace iPhoneMirror::capture {

std::unique_ptr<WirelessCaptureSession> WirelessSessionFactory::create_stream(
    std::shared_ptr<WirelessReceiverHub> receiver,
    std::wstring device_id, CapturePreferences preferences) {
    auto session = std::make_unique<WirelessCaptureSession>(
        std::move(receiver), std::move(device_id), std::move(preferences));
    session->start();
    return session;
}

std::unique_ptr<WirelessCaptureSession> WirelessSessionFactory::create_external(
    std::wstring device_id, CapturePreferences preferences) {
    auto session = std::make_unique<WirelessCaptureSession>(
        std::move(device_id), std::move(preferences));
    session->start();
    return session;
}

} // namespace iPhoneMirror::capture
