#pragma once

namespace garden {
constexpr int defaultSize=168,leoSize=210;
// Settings and diary entries keep permanent IDs. Retired ID 6 stays unused.
enum class Costume { Classic=0, Idol=1, Nymph=2, Kitty=3, Wilis=4, Chuqing=5, Tulip=7, Leo=8 };
// Only Emma's outfits belong to the wardrobe and companion history.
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
// The desktop can also restore and add Leo. Keep his menu index separate
// from the permanent setting ID (the retired 6 leaves a gap).
constexpr int leoIndex=costumeCount,characterCount=costumeCount+1;
constexpr bool isLeo(int id){return id==int(Costume::Leo);}
constexpr int characterIndex(int id){return isLeo(id)?leoIndex:costumeIndex(id);}
constexpr Costume characterAt(int index){return index==leoIndex?Costume::Leo:costumes[index];}
constexpr Costume characterFrom(int id){return characterAt(characterIndex(id));}
constexpr const wchar_t* characterName(int index){return index==leoIndex?L"厂长":roleNames[index];}
}
