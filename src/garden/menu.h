#pragma once
#include <iterator>

namespace garden {
enum class Food { Candy, Strawberry, Cookie, Milk, IceCream, Chicken, Cake, Pizza, Count };
struct Treat { const wchar_t* name; const wchar_t* reply; int seconds,gain; };
inline constexpr Treat treats[]{
    {L"糖果",L"甜甜的，糖纸也好看。",4,2},
    {L"草莓",L"好甜！明年再种一排。",6,5},
    {L"饼干",L"咔嚓，好香呀！",15,8},
    {L"牛奶",L"咕嘟，暖暖的。",22,10},
    {L"冰淇淋",L"嘶，好冰！再来一小口。",40,15},
    {L"炸鸡",L"外面脆脆的，好香！",50,18},
    {L"源麦甜",L"连最后一口都有果香。",90,30},
    {L"披萨",L"最后一丝芝士也吃掉啦。",120,35}
};
static_assert(std::size(treats)==int(Food::Count));
// Stable base-five digits, ordered from fruit to topping.
inline constexpr const wchar_t* ingredients[3][5]{
    {L"草莓",L"芒果",L"黄桃",L"蓝莓",L"榴莲"},
    {L"原味奶冻",L"开心果奶冻",L"玫瑰荔枝奶冻",L"海盐奶冻",L"椰香奶冻"},
    {L"黑巧榛子脆",L"奥利奥碎",L"抹茶慕斯",L"草莓慕斯",L"焦糖碧根果"}
};
constexpr int ingredient(int recipe,int layer){return recipe/(layer==0?25:layer==1?5:1)%5;}
}
