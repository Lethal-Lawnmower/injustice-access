// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <vector>

// Plays short stereo sounds next to the game's own. Speech never goes through here.
namespace ija::audio {

// Interleaved stereo samples at kSampleRate. Returns at once; sounds mix.
void play(std::vector<float> samples);
// Ends all sounds now.
void stop();

}
