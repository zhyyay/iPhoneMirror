#pragma once

#include "Capture/WirelessReceiverHub.h"

#include <memory>
#include <utility>

namespace iPhoneMirror::capture {

// Owns the two independent receiver processes used by the Core API.
// The caller serializes access with CoreApi's state mutex.
class WirelessReceiverManager final {
public:
    std::shared_ptr<WirelessReceiverHub> primary() const noexcept;
    std::shared_ptr<WirelessReceiverHub> media_cast() const noexcept;

    std::shared_ptr<WirelessReceiverHub> get_or_create_primary();
    std::shared_ptr<WirelessReceiverHub> get_or_create_media_cast();

    bool has_receivers() const noexcept;
    std::pair<std::shared_ptr<WirelessReceiverHub>,
        std::shared_ptr<WirelessReceiverHub>> take_all() noexcept;

private:
    std::shared_ptr<WirelessReceiverHub> primary_;
    std::shared_ptr<WirelessReceiverHub> media_cast_;
};

} // namespace iPhoneMirror::capture
