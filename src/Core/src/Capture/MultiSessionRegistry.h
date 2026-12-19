#pragma once

#include "Capture/MultiSessionContext.h"
#include "iPhoneMirror/CoreApi.h"

#include <cstddef>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace iPhoneMirror::capture {

// CoreApi's state_mutex currently serializes this registry together with
// initialization and receiver state. Every method must be called while that
// mutex is held; this class intentionally does not add a second lock.
class MultiSessionRegistry final {
public:
    using ContextPtr = std::shared_ptr<::MultiSessionContext>;

    [[nodiscard]] bool empty() const noexcept { return sessions_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return sessions_.size(); }

    [[nodiscard]] ContextPtr find(iPhoneMirror::SessionHandle handle) const {
        const auto found = sessions_.find(handle);
        return found == sessions_.end() ? nullptr : found->second;
    }

    void insert(iPhoneMirror::SessionHandle handle, ContextPtr context) {
        sessions_.emplace(handle, std::move(context));
    }

    [[nodiscard]] ContextPtr remove(iPhoneMirror::SessionHandle handle) {
        const auto found = sessions_.find(handle);
        if (found == sessions_.end()) return {};
        auto context = std::move(found->second);
        sessions_.erase(found);
        return context;
    }

    [[nodiscard]] std::vector<ContextPtr> snapshot() const {
        std::vector<ContextPtr> result;
        result.reserve(sessions_.size());
        for (const auto& [_, context] : sessions_) result.push_back(context);
        return result;
    }

    [[nodiscard]] std::vector<ContextPtr> take_all() {
        std::vector<ContextPtr> result;
        result.reserve(sessions_.size());
        for (auto& [_, context] : sessions_) result.push_back(std::move(context));
        sessions_.clear();
        return result;
    }

    [[nodiscard]] iPhoneMirror::SessionHandle allocate_handle() noexcept {
        return next_handle_++;
    }

private:
    std::unordered_map<iPhoneMirror::SessionHandle, ContextPtr> sessions_;
    iPhoneMirror::SessionHandle next_handle_{1};
};

} // namespace iPhoneMirror::capture
