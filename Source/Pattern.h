// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
namespace loimi {
// One quarter note per second, four rows per beat, eight beats per pass.
// Keep each lane's local clock independent of edits to other lanes.
struct Note { int pitch, row, duration, velocity; };
inline constexpr int rows = 32;
inline constexpr double secondsPerRow = .25;
inline constexpr int cycle(int lane) { return lane == 0 ? 16 : 32; }
inline constexpr int localRow(int lane,int row) { return row % cycle(lane); }
template<class Emit> void playPattern(int lane, bool alternate, Emit emit) {
    constexpr std::array notes{55,60,64,60};
    for(int row=0; row<rows; ++row) {
        const int at=localRow(lane,row);
        if(lane==0 && at%4==1)
            emit(Note{notes[at/4],row,alternate?1:3,alternate?92:68});
        if(lane==1 && at==2)
            emit(Note{43,row,26,48});
    }
}
}
