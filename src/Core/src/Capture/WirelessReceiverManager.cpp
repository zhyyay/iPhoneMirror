#include "Capture/WirelessReceiverManager.h"

namespace iPhoneMirror::capture {

std::shared_ptr<WirelessReceiverHub> WirelessReceiverManager::primary() const noexcept {
    return primary_;
}

std::shared_ptr<WirelessReceiverHub> WirelessReceiverManager::media_cast() const noexcept {
    return media_cast_;
}

std::shared_ptr<WirelessReceiverHub> WirelessReceiverManager::get_or_create_primary() {
    if (!primary_) primary_ = std::make_shared<WirelessReceiverHub>();
    return primary_;
}

std::shared_ptr<WirelessReceiverHub> WirelessReceiverManager::get_or_create_media_cast() {
    if (!media_cast_) media_cast_ = std::make_shared<WirelessReceiverHub>();
    return media_cast_;
}

bool WirelessReceiverManager::has_receivers() const noexcept {
    return static_cast<bool>(primary_) || static_cast<bool>(media_cast_);
}

std::pair<std::shared_ptr<WirelessReceiverHub>,
    std::shared_ptr<WirelessReceiverHub>> WirelessReceiverManager::take_all() noexcept {
    return {std::move(primary_), std::move(media_cast_)};
}

} // namespace iPhoneMirror::capture
