#pragma once

namespace CrazyDiamondMachine
{
    /** Host transport snapshot handed to engines each block (plain data, real-time safe). */
    struct Transport
    {
        double bpm = 120.0;
        bool isPlaying = false;
        bool hasPpq = false;
        double ppqPosition = 0.0; // quarter notes, at sample 0 of the current render call
    };
}
