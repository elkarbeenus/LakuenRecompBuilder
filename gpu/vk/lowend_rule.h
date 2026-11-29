// Copyright (C) 2026 Sacrappy (HeyListen); the fog part, taken into LaküenRecomp (GPL-3.0-or-later)
// Low-end GPUs: the volumetric fog's programs (the Volumetric fog row, vk_draw.cpp dispatch), the Lowest quality preset's rows (Render
// resolution 33%, the handheld profile, the fog off: vk_menu.cpp apply_preset) and the first-start measure that chooses it
// (menu_first_run_lowend), and the VRAM mirror in place of the present's wait on AMD's (vk_memory.cpp mirror_on, vk_replay.cpp).
// tests/test_lowend_rule.py; the measures: docs/research/lowend-laptop.md
#pragma once
#include <cstdint>

namespace lowend_rule {

// The volumetric fog: 27ee9883e2a20323 (a 96x72x88 froxel volume with shadow lookups), ee7764a6b1ef459c (48x36x48) and
// 1e2fcee33a0c7209 (the 96x72 pass after the first). The first and the third ping-pong two sets of images by frame parity, so a
// lower rate is wrong (GPU11: the haze goes, or a white-out); left out from the start they write nothing and the scene reads no
// haze: no black, flashing or undefined parts (GPU11's pictures in Hyrule Field and the Lost Woods). On a Ryzen 7 5700U's Vega 8
// they cost about 9 ms of a 60 ms frame; on an RTX 3050 0.6-1.1 ms
inline bool fog_program(uint64_t key) {
    return key == 0x27ee9883e2a20323ull || key == 0xee7764a6b1ef459cull || key == 0x1e2fcee33a0c7209ull;
}
/// Whether the fog runs: RX_VK_FOG (env: -1 unset, else 0 off / 1 on) over the row (row: opts.fog, 1 on)
inline bool fog_on(int env, int row) { return env >= 0 ? env != 0 : row != 0; }
/// Which of the three fog programs this is, in the order above (0 to 2), -1 for any other program
inline int fog_program_index(uint64_t key) {
    return key == 0x27ee9883e2a20323ull ? 0 : key == 0xee7764a6b1ef459cull ? 1 : key == 0x1e2fcee33a0c7209ull ? 2 : -1;
}
/// The row applies at once: what a fog program's dispatch does now. While the fog runs, Run. Once it is switched off the volume
/// would keep the last haze it was given (frozen in the distance), so the program's next kFogClears dispatches Clear the images they
/// write (the first and the third ping-pong two sets by frame parity, so more than two) and later ones are left out (Skip). Off
/// from the start nothing was written: Skip at once. On again: Run, from the images as they are.
enum class FogStep { Run, Clear, Skip };
constexpr int kFogClears = 6;
struct FogGate {
    bool was_on = false;
    int left[3] = {0, 0, 0};
    FogStep step(bool on, int program) {
        if (program < 0 || program > 2) return FogStep::Run;
        if (on) {
            was_on = true;
            left[program] = 0;
            return FogStep::Run;
        }
        if (was_on) {   // (the first dispatch since it was on: every program's clears begin)
            was_on = false;
            for (int& n : left) n = kFogClears;
        }
        if (left[program] > 0) {
            left[program]--;
            return FogStep::Clear;
        }
        return FogStep::Skip;
    }
};

}  // namespace lowend_rule
