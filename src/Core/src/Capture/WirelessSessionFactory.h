#pragma once

#include "Capture/ICaptureSession.h"
#include "Capture/WirelessReceiverHub.h"

#include <memory>
#include <string>

namespace iPhoneMirror::capture {

class WirelessCaptureSession;

class WirelessSessionFactory final {
public:
    [[nodiscard]] static std::unique_ptr<WirelessCaptureSession> create_stream(
        std::shared_ptr<WirelessReceiverHub> receiver,
        std::wstring device_id, CapturePreferences preferences);

    [[nodiscard]] static std::unique_ptr<WirelessCaptureSession> create_external(
        std::wstring device_id, CapturePreferences preferences);
};

} // namespace iPhoneMirror::capture
