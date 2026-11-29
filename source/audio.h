#pragma once

#include <string>

enum class Sfx {
    Select,    // button/continue
    Pop1,      // connect
    Pop2,
    Pop3,
    Pop4,      
    WinReset,  // complete / reset
    Back,
    Count
};

inline Sfx popSfx(int index) { return (Sfx)((int)Sfx::Pop1 + (index < 0 ? 0 : index > 3 ? 3 : index)); }

enum class AudioStatus {
    NotStarted,
    Ok,          
    NoFirmware,  
    InitFailed,  
};

struct AudioInfo {
    AudioStatus status = AudioStatus::NotStarted;
    unsigned result = 0;  
    int loaded = 0;       
    int total = 0;
};

namespace audio {
bool init();
void shutdown();
void play(Sfx id);
void setEnabled(bool on);
bool enabled();
const AudioInfo& info();
}  // namespace audio
