#pragma once

#include "Capture/ICaptureSession.h"
#include "Renderer/D3D11PreviewRenderer.h"

#include <Windows.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>

// Internal state shared by the legacy multi-session C API. Keep this as a
// data-only extraction: lifecycle and renderer ownership semantics remain in
// CoreApi.cpp until the registry can be moved without changing lock ordering.
struct MultiSessionContext {
    mutable std::shared_mutex lifecycle_mutex;
    std::mutex renderers_mutex;
    std::shared_ptr<iPhoneMirror::capture::ICaptureSession> capture;
    std::unordered_map<HWND,
        std::unique_ptr<iPhoneMirror::renderer::D3D11PreviewRenderer>> renderers;
    iPhoneMirror::capture::CapturePreferences preferences;
    float corner_radius{0.1784F};
    float corner_exponent{2.36F};
    std::string wired_device_identity;
    bool stopped{};
    std::atomic_bool accepting_renderers{true};
};
