#include "../src/garden/feeding.h"
#include <cassert>
#include <cstdio>
#include <string_view>
int main(){
    using namespace garden;
    assert(std::size(treats)==8);
    assert(std::wstring_view(treats[int(Food::Cake)].name)==L"蛋糕");
    for(int i=0;i<8;++i){
        constexpr int seconds[]{60,6,15,22,40,50,90,120};
        constexpr int points[]{12,5,8,10,15,18,30,35};
        assert(treats[i].seconds==seconds[i] && treats[i].gain==points[i]);
    }
    for(int i=0;i<125;++i){
        int v=0;
        for(int j=0;j<3;++j) v=v*5+ingredient(i,j);
        assert(i==v);
    }
    puts("PASS: menu and recipe identifiers");
}
