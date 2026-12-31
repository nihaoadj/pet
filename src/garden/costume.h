#pragma once

namespace garden {
// Settings and diary entries keep permanent IDs. Retired ID 6 stays unused.
enum class Costume { Classic=0, Idol=1, Nymph=2, Kitty=3, Wilis=4, Chuqing=5, Tulip=7 };
// Menu commands, portraits and previews use dense indices.
constexpr Costume costumes[]{Costume::Classic,Costume::Idol,Costume::Nymph,Costume::Kitty,
                             Costume::Wilis,Costume::Chuqing,Costume::Tulip};
constexpr int costumeCount=sizeof(costumes)/sizeof(costumes[0]);
constexpr int costumeIndex(int id) {
    for(int i=0;i<costumeCount;++i)if(int(costumes[i])==id)return i;
    return 1; // Idol is the default for unknown settings.
}
constexpr Costume costumeFrom(int id) {
    return costumes[costumeIndex(id)];
}
}
