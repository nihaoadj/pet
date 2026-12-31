#pragma once

namespace garden {
// Stable settings.ini values and menu offsets. Append new skins at the end.
enum class Costume { Classic=0, Idol=1, Nymph=2, Kitty=3, Wilis=4 };
constexpr Costume costumeFrom(int id) {
    return id>=0 && id<=int(Costume::Wilis)?Costume(id):Costume::Idol;
}
}
