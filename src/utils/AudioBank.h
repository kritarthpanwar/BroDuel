#pragma once

#include "utils/Types.h"

namespace bro {

// Short synthesized placeholders. Drop-in replacements later: load a file
// in Load() instead of MakeSound(), and keep the Sfx ids stable.
class AudioBank {
public:
    void Load();
    void Unload();
    void Play(Sfx sfx);

private:
    bool ready = false;
    Sound base[static_cast<int>(Sfx::Count)]{};
    Sound alias[static_cast<int>(Sfx::Count)][3]{};
    int cursor[static_cast<int>(Sfx::Count)]{};
};

}  // namespace bro
