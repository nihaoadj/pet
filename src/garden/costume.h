#pragma once

namespace garden {
// Settings and diary entries keep permanent IDs. Retired ID 6 stays unused.
enum class Costume { Classic=0, Idol=1, Nymph=2, Kitty=3, Wilis=4, Chuqing=5, Tulip=7 };
// Menu commands, portraits and previews use dense indices.
constexpr Costume costumes[]{Costume::Classic,Costume::Idol,Costume::Nymph,Costume::Kitty,
                             Costume::Wilis,Costume::Chuqing,Costume::Tulip};
constexpr int costumeCount=sizeof(costumes)/sizeof(costumes[0]);
// Shared by the wardrobe, tray, feeding and diary. Index by menu position, never by save ID.
inline constexpr const wchar_t* roleNames[]{
    L"艾玛·伍兹",L"PerVade.Emma",L"长夏永不凋落",L"异想Hello Kitty",L"维丽斯",L"初晴",L"郁金香之梦"
};
static_assert(sizeof(roleNames)/sizeof(roleNames[0])==costumeCount);
constexpr int costumeIndex(int id) {
    for(int i=0;i<costumeCount;++i)if(int(costumes[i])==id)return i;
    return 1; // Idol is the default for unknown settings.
}
constexpr Costume costumeFrom(int id) {
    return costumes[costumeIndex(id)];
}
}
