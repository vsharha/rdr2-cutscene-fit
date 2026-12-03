// Copyright (c) 2026 Viktor Sharha

#pragma once

#include <cstdint>

// Watches the game's Bink video playback through the exports of bink2w64.dll.
namespace video {

// Creates hooks on BinkDoFrameAsyncMulti and BinkNextFrame without enabling them.
// Returns false, after logging why, when bink2w64.dll or an export is missing; the
// plugin works without these hooks.
bool create();

// Whether a video decoded or advanced a frame within the last kPlayingWindowMs. Videos
// are drawn as a 16:9 picture with the game's own side bars covering the rest of the
// screen, so the plugin leaves the letterbox alone meanwhile.
constexpr std::uint64_t kPlayingWindowMs = 250;
bool playing();

}  // namespace video
