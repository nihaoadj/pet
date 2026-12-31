#include "../src/garden/feeding_window.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>

using namespace garden;
namespace {
constexpr Food order[]{Food::Strawberry,Food::Cookie,Food::Milk,Food::IceCream,
                       Food::Chicken,Food::MilkTea,Food::Cake,Food::Pizza};
static_assert(std::size(order)==std::size(treats));
void arrangement(){
    using namespace feeding;
    for(int i=0;i<int(std::size(order));++i) {
        const auto id=int(order[i]);
        auto center=tileCenter(id);
        assert(center.x==53+82*(i%4) && center.y==68+88*(i/4));
        assert(choiceAt(float(center.x),float(center.y))==id);
        if(i)assert(treats[int(order[i-1])].seconds<=treats[id].seconds);
    }
    assert(choiceAt(330,21)==closeButton);
    assert(choiceAt(214,202)==editButton);
    assert(choiceAt(5,27)==-1 && choiceAt(10,95)==-1 && choiceAt(70,245)==-1);
    assert(choiceAt(289,24)==shareButton);
    TrayView v;
    v.page=Page::Recipe;
    for(int i=0;i<15;++i)
        assert(v.controlAt(66.f+110*(i/5),117.f+25*(i%5))==optionBase+i);
    assert(v.controlAt(260,22)<0);
    v.favorites.set();
    assert(v.controlAt(260,22)==savedButton);
    v.page=Page::Saved;
    std::set<decltype(Sprite{}.pixels)> appearance;
    for(int i=0;i<125;++i) {
        v.offset=(i/5)*5;
        assert(v.savedRecipe(i%5)==i);
        assert(v.controlAt(40.f,65.f+36*(i%5))==savedBase+i%5);
        assert(appearance.insert(sprite(Food::Cake,false,i).pixels).second);
    }
    assert(v.controlAt(288,250)<0);
    for(auto food:{Food::Cake,Food::Pizza}){
        appearance.clear();
        for(int i=1;i<=8;++i)assert(appearance.insert(sprite(food,false,0,i).pixels).second);
    }
    v.page=Page::Guests;
    for(unsigned slot=0;slot<8;++slot){
        v.slot=slot;
        for(unsigned mask=0;mask<256;++mask){
            v.available=mask;
            v.guests=255;
            unsigned expected=mask | (1u<<slot);
            assert(v.participants()==expected);
            assert((v.controlAt(133,245)==confirmButton)==(expected!=(1u<<slot)));
            for(int i=0;i<8;++i){
                int c=v.controlAt(95.f+164*(i%2),121.f+31*(i/2));
                assert(c==(unsigned(i)!=slot && (mask&(1u<<i))?personBase+i:-1));
            }
        }
    }
    puts("PASS: two rows, DIY, 125 favorites, every guest mask and host");
}

struct TrayTest {
    Garden pet{23};
    FoodTray tray;
    HWND owner=nullptr,panel=nullptr;
    RECT rect{};
    static constexpr int size=168;
    static LRESULT CALLBACK handler(HWND h,UINT msg,WPARAM w,LPARAM l){
        if(msg==FoodTray::event){
            auto* t=reinterpret_cast<TrayTest*>(GetWindowLongPtrW(h,GWLP_USERDATA));
            t->tray.input(t->pet,UINT(w),l,size);
            t->tray.follow(h,t->pet,size);
            return 0;
        }
        return DefWindowProcW(h,msg,w,l);
    }
    void open(Area area={0,0,1280,720}){
        pet.play(Scene::Idle);
        assert(tray.open(owner,pet,area,size));
        panel=FindWindowW(L"EmmaWoods.Pixel.FoodTray.v1",nullptr);
        assert(panel && GetWindowRect(panel,&rect));
        assert(rect.left>=area.left && rect.top>=area.top && rect.right<=area.right && rect.bottom<=area.bottom);
    }
    LPARAM pixel(int x,int y) const {
        return MAKELPARAM(MulDiv(x,rect.right-rect.left,352),MulDiv(y,rect.bottom-rect.top,282));
    }
    void click(int x,int y) const {
        const auto pos=pixel(x,y);
        SendMessageW(panel,WM_LBUTTONDOWN,MK_LBUTTON,pos);
        SendMessageW(panel,WM_LBUTTONUP,0,pos);
    }
    void run(){
        auto instance=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.lpfnWndProc=handler;wc.hInstance=instance;
        wc.lpszClassName=L"Garden.Test.Tray";
        assert(RegisterClassW(&wc) && FoodTray::registerClass(instance));
        owner=CreateWindowExW(WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,0,0,
            size,size,nullptr,nullptr,instance,nullptr);
        assert(owner);
        SetWindowLongPtrW(owner,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        pet.pet.x=400;pet.pet.y=500;
        tray.recipe=79;
        tray.available=0xff;tray.slot=1;
        int requests=0,bookmarks=0;
        Food item=Food::Count;
        unsigned invited=0;bool share=false;
        int code=-1;
        tray.request=[&](Food food,int recipe,unsigned mask,bool together,float,float,float,bool){
            ++requests;item=food;invited=mask;share=together;code=recipe;
        };
        tray.bookmark=[&](int recipe,bool favorite){
            ++bookmarks;
            assert(recipe==47 && favorite==(bookmarks==1));
        };
        // Only the coordinator may advance an accepted request beyond Offer.
        for(int i=0;i<8;++i){
            open({0,0,284,212});
            click(53+82*(i%4),68+88*(i/4));
            assert(requests==i+1 && item==order[i] && invited==2 && !share);
            assert(!IsWindowVisible(panel) && pet.scene==Scene::Offer && pet.serving.selected);
            if(item==Food::Cake)assert(code==79 && pet.serving.recipe==79);
            tray.cancel(pet);
        }
        open();
        click(216,201);
        assert(tray.page==feeding::Page::Recipe && tray.draft==79);
        tray.poll(pet,{-40,-40},size,21);
        assert(IsWindowVisible(panel));
        for(int i=0;i<125;++i){
            click(66,117+25*(i/25));
            click(176,117+25*(i/5%5));
            click(286,117+25*(i%5));
            assert(tray.draft==i && tray.recipe==79);
        }
        click(66,142);click(286,167);
        assert(tray.draft==47);
        click(292,67);
        assert(bookmarks==1 && tray.favorites.test(47));
        click(205,67);
        assert(tray.draft!=47);
        click(269,21);click(44,65);
        assert(tray.page==feeding::Page::Recipe && tray.draft==47);
        click(260,255);
        assert(tray.page==feeding::Page::Guests && tray.people()==8);
        for(int i=3;i<8;++i)click(95+164*(i%2),121+31*(i/2));
        assert(tray.people()==3 && tray.participants()==7);
        tray.available=0xfb;
        tray.invalidate();
        assert(tray.people()==2 && tray.participants()==3);
        click(92,255);
        assert(requests==9 && share && code==47 && invited==3 && item==Food::Cake);
        assert(!IsWindowVisible(panel) && pet.scene==Scene::Offer);
        tray.cancel(pet);
        open();
        click(217,205);click(269,21);click(44,65);
        click(296,65);
        assert(bookmarks==2 && tray.favorites.none());
        click(330,21);
        assert(!IsWindowVisible(panel) && requests==9 && tray.recipe==79);
        tray.available=2;
        open();
        click(259,21);click(299,156);
        assert(tray.people()==1 && tray.page==feeding::Page::Guests);
        click(90,251);
        assert(IsWindowVisible(panel) && requests==9);
        click(29,21);click(259,21);click(216,202);
        click(95,254);
        assert(requests==10 && !share && invited==2 && code==79 && item==Food::Cake);
        tray.cancel(pet);
        open();
        SendMessageW(panel,WM_LBUTTONDOWN,MK_LBUTTON,pixel(53,68));
        SendMessageW(panel,WM_LBUTTONUP,0,MAKELPARAM(-30,-30));
        assert(requests==10 && !IsWindowVisible(panel) && pet.scene==Scene::Withdraw);
        DWORD before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        for(int i=0;i<50;++i){
            open();
            click(214,202);
            SendMessageW(panel,WM_CANCELMODE,0,0);
            assert(!IsWindowVisible(panel) && requests==10);
        }
        assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=before+1);
        DestroyWindow(owner);
        puts("PASS: native menu, all 125 recipes, bookmark, shuffle, share, deferred admission, cancel, GDI cleanup");
    }
};
}
int main(int argc,char** argv) {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    if(argc==1){arrangement();return 0;}
    if(std::strcmp(argv[1],"--windows")!=0)return 2;
    wchar_t name[80];
    swprintf_s(name,L"Garden.Tray.Test.%lu",GetCurrentProcessId());
    HDESK desktop=CreateDesktopW(name,nullptr,nullptr,0,GENERIC_ALL,nullptr);
    assert(desktop && SetThreadDesktop(desktop));
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    TrayTest{}.run();
    Gdiplus::GdiplusShutdown(token);
}
