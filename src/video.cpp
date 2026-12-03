// Copyright (c) 2026 Viktor Sharha

#include "video.h"

#include <atomic>
#include <windows.h>

#include <MinHook.h>

#include "common/log.h"
#include "inflight.h"

namespace video {
namespace {

// Bink 2: BinkDoFrameAsyncMulti(HBINK, U32* threads, S32 count) -> S32;
// BinkNextFrame(HBINK).
using DoFrameAsyncMultiFn = std::int32_t (*)(void*, std::uint32_t*, std::int32_t);
using HandleFn = void (*)(void*);

DoFrameAsyncMultiFn g_do_frame_original = nullptr;
HandleFn g_next_original = nullptr;

// GetTickCount64 at the latest BinkDoFrameAsyncMulti or BinkNextFrame; 0 before the first.
std::atomic<std::uint64_t> g_last_frame_ms{0};

void record_frame() {
    g_last_frame_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

std::int32_t do_frame_detour(void* handle, std::uint32_t* threads, std::int32_t count) {
    [[maybe_unused]] const inflight::Guard guard;
    record_frame();
    return g_do_frame_original(handle, threads, count);
}

void next_detour(void* handle) {
    [[maybe_unused]] const inflight::Guard guard;
    record_frame();
    g_next_original(handle);
}

bool hook(HMODULE module, const char* name, void* detour, void** original) {
    const FARPROC target = GetProcAddress(module, name);
    if (target == nullptr) {
        logger::info("video hooks: bink2w64.dll has no export {}", name);
        return false;
    }
    const MH_STATUS status = MH_CreateHook(reinterpret_cast<LPVOID>(target), detour, original);
    if (status != MH_OK) {
        logger::info("video hooks: MH_CreateHook on {} failed: {}", name, MH_StatusToString(status));
        return false;
    }
    return true;
}

}  // namespace

bool create() {
    const HMODULE module = GetModuleHandleW(L"bink2w64.dll");
    if (module == nullptr) {
        logger::info("video hooks: bink2w64.dll is not loaded");
        return false;
    }
    const bool created = hook(module, "BinkDoFrameAsyncMulti", reinterpret_cast<void*>(&do_frame_detour),
                              reinterpret_cast<void**>(&g_do_frame_original)) &&
                         hook(module, "BinkNextFrame", reinterpret_cast<void*>(&next_detour),
                              reinterpret_cast<void**>(&g_next_original));
    if (!created) {
        for (const char* name : {"BinkDoFrameAsyncMulti", "BinkNextFrame"}) {
            MH_RemoveHook(reinterpret_cast<LPVOID>(GetProcAddress(module, name)));
        }
    }
    return created;
}

bool playing() {
    const std::uint64_t last = g_last_frame_ms.load(std::memory_order_relaxed);
    return last != 0 && GetTickCount64() - last < kPlayingWindowMs;
}

}  // namespace video
