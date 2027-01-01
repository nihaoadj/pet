#pragma once
#include "../preferences.h"
#include "costume.h"
#include <array>
#include <climits>

namespace garden {
// Scale the canvas at placement and resize together. Both roles still save
// the same zoom percentage and share the bottom edge on the same monitor.
inline int roleSize(int id,int zoom,UINT dpi){
    return MulDiv((isLeo(id)?leoSize:defaultSize)*zoom,dpi,9600);
}
// The original pet keeps the original directory. Slot numbers stay stable
// when a different character leaves, including when slot zero leaves.
struct Roster {
    static constexpr unsigned capacity=8;
    static constexpr unsigned mask=(1u<<capacity)-1;
    unsigned active=1;
    std::wstring file;

    void load(const std::wstring& root) {
        if(root.empty())return;
        file=root+L"\\layout.ini";
        unsigned saved=GetPrivateProfileIntW(L"Desktop",L"Roles",1,file.c_str());
        active=saved && !(saved&~mask)?saved:1;
    }
    bool save() const {
        return !file.empty() && WritePrivateProfileStringW(L"Desktop",L"Roles",
                   std::to_wstring(active).c_str(),file.c_str())!=FALSE;
    }
    static std::wstring folder(const wchar_t* root,unsigned slot) {
        if(!slot)return root;
        return std::wstring(root)+L"\\Role"+std::to_wstring(slot+1);
    }
    static unsigned vacancy(unsigned taken) {
        for(unsigned i=0;i<capacity;++i)if(!(taken&(1u<<i)))return i;
        return capacity;
    }
    // Try the space immediately beside the clicked pet first, then nearby
    // rows. Keep the new window on the same monitor, including negative X.
    static POINT beside(const RECT& origin,const Area& area,int size,
                        const std::array<RECT,capacity>& occupied) {
        int left=area.left,right=std::max(left,area.right-size);
        int step=std::max(1,size+size/12);
        POINT best{left,area.limitY(origin.bottom-size,size)};
        long long least=LLONG_MAX;
        auto offset=[](int i){return i%2?(i+1)/2:-i/2;}; // 0, 1, -1, 2, -2, ...
        for(int row=0;row<=2*int(capacity);++row) {
            int y=area.limitY(origin.bottom-size-offset(row)*step,size);
            for(int col=row?0:1;col<=2*int(capacity);++col) {
                int dx=offset(col);
                int x=dx>0?origin.right-size+dx*step:origin.left+dx*step;
                x=std::clamp(x,left,right);
                long long overlap=0;
                RECT candidate{x,y,x+size,y+size},intersection{};
                for(auto& other:occupied)if(IntersectRect(&intersection,&candidate,&other))
                    overlap+=1LL*(intersection.right-intersection.left)*(intersection.bottom-intersection.top);
                if(!overlap)return {x,y};
                if(overlap<least){least=overlap;best={x,y};}
            }
        }
        return best;
    }
};
}
