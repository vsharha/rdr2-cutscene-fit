// Copyright (c) 2026 Viktor Sharha

#include "zoom.h"

#include <atomic>
#include <cmath>
#include <cstring>

#include <MinHook.h>

#include "common/log.h"
#include "inflight.h"
#include "layout.h"
#include "state.h"
#include "video.h"

namespace zoom {

const char* name(Start start) {
    switch (start) {
        case Start::Cut:
            return "cut";
        case Start::Letterbox:
            return "letterbox";
    }
    return "?";
}

namespace {

// Offsets in the camera frame passed to the viewport builder.
constexpr std::uintptr_t kFovOffset = 0x60;  // float, vertical field of view in degrees
constexpr std::uintptr_t kFlagsOffset = 0xCC;  // u16
// Set, with 0x40, on the frame of a camera cut.
constexpr std::uint16_t kCutFlag = 0x80;
// A weight lower than the previous call's by more than this counts as falling. Float
// noise at 1.0 is around 1e-7; a slide-out of 0.25 s at 1000 fps still drops about
// 4e-3 per call.
constexpr float kFallTolerance = 1e-4f;
// Maximum frames after a cut that a weight drop still counts as a cut-accompanied
// slide-out exit (the game sometimes starts dropping weight 2 frames after the exit cut).
constexpr std::uint32_t kExitCutFrames = 3;
// A newly-enabled letterbox already at or above this weight started straight in (for
// example from a loading screen or mission replay) instead of sliding in over gameplay.
constexpr float kFullWeight = 0.99f;
constexpr double kPi = 3.14159265358979323846;

using Fn = char (*)(std::int64_t*, std::uint8_t*, std::int64_t*, std::uint8_t*);

Fn g_original = nullptr;
std::uintptr_t g_enable = 0;
std::uintptr_t g_top_bottom_on = 0;
std::uintptr_t g_weight = 0;
Start g_start = Start::Cut;
std::atomic<bool> g_active{false};
std::atomic<std::uint32_t> g_transitions{0};
std::atomic<std::uint32_t> g_slide_out_exits{0};
std::atomic<std::uint32_t> g_ease_outs{0};
std::atomic<bool> g_previous_video{false};
std::atomic<bool> g_previous_letterbox{false};
// Set once the letterbox weight has started falling; cleared when the letterbox is gone.
std::atomic<bool> g_leaving{false};
// Set while the zoom is easing out with the bars; implies g_leaving and g_active.
std::atomic<bool> g_easing{false};
std::atomic<std::uint32_t> g_frames_since_cut{kExitCutFrames + 1};
std::atomic<float> g_previous_weight{0.0f};
std::atomic<float> g_fov_input{0.0f};
std::atomic<float> g_fov_output{0.0f};

float correct(float fov, float scale) {
    const double half = static_cast<double>(fov) * (kPi / 360.0);
    return static_cast<float>(2.0 * std::atan(static_cast<double>(scale) * std::tan(half)) *
                              (180.0 / kPi));
}

void set_active(bool active) {
    if (g_active.load(std::memory_order_relaxed) != active) {
        g_active.store(active, std::memory_order_relaxed);
        g_transitions.fetch_add(1, std::memory_order_relaxed);
    }
}

// Runs on a game thread once per frame: no allocation, logging or locks.
char detour(std::int64_t* p1, std::uint8_t* frame, std::int64_t* p3, std::uint8_t* owner) {
    [[maybe_unused]] const inflight::Guard guard;
    if (frame == nullptr || !state::applicable()) {
        set_active(false);
        g_leaving.store(false, std::memory_order_relaxed);
        g_easing.store(false, std::memory_order_relaxed);
        g_previous_letterbox.store(false, std::memory_order_relaxed);
        g_frames_since_cut.store(kExitCutFrames + 1, std::memory_order_relaxed);
        g_previous_weight.store(0.0f, std::memory_order_relaxed);
        return g_original(p1, frame, p3, owner);
    }

    // A letterbox without top and bottom bars is a 16:9 box around a menu, which the
    // game does not crop, and a video is a fixed 16:9 picture; neither is zoomed.
    const bool video = video::playing();
    const bool letterbox =
        load<std::uint8_t>(g_enable) != 0 && load<std::uint8_t>(g_top_bottom_on) != 0 && !video;
    const bool letterbox_started =
        letterbox && !g_previous_letterbox.exchange(letterbox, std::memory_order_relaxed);
    const float weight = load<float>(g_weight);
    // The end of a video replaces the whole picture, which hides the change of field of
    // view as a camera cut does.
    const bool video_ended = g_previous_video.exchange(video, std::memory_order_relaxed) && !video;
    const bool cut =
        video_ended ||
        (load<std::uint16_t>(reinterpret_cast<std::uintptr_t>(frame) + kFlagsOffset) & kCutFlag) != 0;
    const std::uint32_t prev_frames_since_cut = g_frames_since_cut.load(std::memory_order_relaxed);
    const std::uint32_t frames_since_cut =
        cut ? 0u : (prev_frames_since_cut <= kExitCutFrames ? prev_frames_since_cut + 1u : prev_frames_since_cut);
    g_frames_since_cut.store(frames_since_cut, std::memory_order_relaxed);
    const bool previous_cut = prev_frames_since_cut == 0u;
    const bool recent_cut = frames_since_cut <= kExitCutFrames;
    bool active = g_active.load(std::memory_order_relaxed);
    bool leaving = g_leaving.load(std::memory_order_relaxed);
    bool easing = g_easing.load(std::memory_order_relaxed);

    if (!letterbox || state::force_zoom()) {
        leaving = false;
        easing = false;
    } else if (!leaving && weight < g_previous_weight.load(std::memory_order_relaxed) - kFallTolerance) {
        leaving = true;
        if (active) {
            // A recent cut hides the jump back to the normal field of view; without one
            // the zoom eases out with the bars.
            if (recent_cut) {
                active = false;
                g_slide_out_exits.fetch_add(1, std::memory_order_relaxed);
            } else {
                easing = true;
                g_ease_outs.fetch_add(1, std::memory_order_relaxed);
            }
        }
    }
    g_previous_weight.store(weight, std::memory_order_relaxed);
    g_leaving.store(leaving, std::memory_order_relaxed);

    if (leaving) {
        if (cut || !(weight > 0.0f)) {
            easing = false;
        }
        if (!easing) {
            active = false;
        }
    } else if (state::force_zoom() || g_start == Start::Letterbox) {
        active = letterbox;
    } else if (!letterbox) {
        active = false;
    } else if (!active) {
        // kDrawnEnable is double-buffered and can turn on one frame after the opening cut,
        // and loads such as mission replays enter a cutscene with weight already at 1.0.
        active = cut || (letterbox_started && (previous_cut || weight >= kFullWeight));
    }
    g_easing.store(easing, std::memory_order_relaxed);
    set_active(active);

    const auto fov_address = reinterpret_cast<std::uintptr_t>(frame) + kFovOffset;
    const float input = load<float>(fov_address);
    const float scale = state::zoom_scale();
    if (!active || !(input > 0.0f && input < 180.0f) || !(scale > 0.0f && std::isfinite(scale))) {
        return g_original(p1, frame, p3, owner);
    }

    // While easing, the factor goes from the full zoom at weight 1 to none at weight 0,
    // like the size of the bars.
    const float applied = easing ? 1.0f - (1.0f - scale) * (weight < 1.0f ? weight : 1.0f) : scale;
    const float corrected = correct(input, applied);
    store(fov_address, corrected);
    const char result = g_original(p1, frame, p3, owner);
    // The gameplay camera reads this field back as its next input, so leaving the
    // corrected value there compounds the zoom every frame.
    store(fov_address, input);

    g_fov_input.store(input, std::memory_order_relaxed);
    g_fov_output.store(corrected, std::memory_order_relaxed);
    return result;
}

}  // namespace

bool create(const game::Addresses& addresses, Start start) {
    g_enable = addresses.anchor + letterbox::kDrawnEnable;
    g_top_bottom_on = addresses.anchor + letterbox::kDrawnTopBottomOn;
    g_weight = addresses.anchor + letterbox::kWeight;
    g_start = start;
    const MH_STATUS status = MH_CreateHook(reinterpret_cast<LPVOID>(addresses.zoom),
                                           reinterpret_cast<LPVOID>(&detour),
                                           reinterpret_cast<LPVOID*>(&g_original));
    if (status != MH_OK) {
        logger::info("zoom hook: MH_CreateHook failed: {}", MH_StatusToString(status));
        return false;
    }
    return true;
}

bool active() {
    return g_active.load(std::memory_order_relaxed);
}

std::uint32_t transitions() {
    return g_transitions.load(std::memory_order_relaxed);
}

std::uint32_t ease_outs() {
    return g_ease_outs.load(std::memory_order_relaxed);
}

std::uint32_t slide_out_exits() {
    return g_slide_out_exits.load(std::memory_order_relaxed);
}

Fov last_fov() {
    return {g_fov_input.load(std::memory_order_relaxed), g_fov_output.load(std::memory_order_relaxed)};
}

}  // namespace zoom
