#pragma once
// Small Windows list icons have only a few pixels for each button eye.
// Each row describes the left half of the classic straw-hat portrait.
namespace classicIcon {
constexpr char pixels16[16][9]{
    "......gg",
    ".....gvc",
    "....gvcv",
    "....ihhi",
    "..gscvvc",
    ".gcioihm",
    "gioohmpf",
    ".iohabap",
    "...mbwtf",
    "...habap",
    "...omrrp",
    "....hdpn",
    "....mudp",
    "...ohwup",
    "...uwjwu",
    "...owjkk"
};
constexpr char pixels20[20][11]{
    ".......ggg",
    "......gvcv",
    ".....gvcvc",
    ".....ovscs",
    ".....ihhii",
    "...gscvvcv",
    ".gscigioom",
    "gcioohhmpf",
    "gioomhmppf",
    ".ioohpabap",
    "....mbbwtf",
    "....hhabap",
    "....omhrrp",
    ".....hdppf",
    ".....mudpn",
    ".....h.wdp",
    ".....muwup",
    "....uwjwuf",
    "....owjwuu",
    "....uwjkkk"
};
constexpr char pixels24[24][13]{
    ".........ggg",
    ".......ggcvc",
    "......gcvvcv",
    "......gvscvc",
    ".....gscvcsc",
    ".....ihhhhii",
    "...gscvvcvcv",
    ".ggcsgigiooh",
    "gcsigiohhmmp",
    "gioiohmhmppf",
    ".ioomhmpabap",
    "..iihhpabtbp",
    "....omhatwwt",
    ".....hhpbtbp",
    ".....mhpabap",
    ".....ohprrpf",
    "......mdppdp",
    "......hudpnn",
    "......m.wdpp",
    "......huwudp",
    ".....uowwwup",
    ".....uwjwwuf",
    "....owwjjuuu",
    "....uwwjkkkk"
};
template<size_t Height,size_t Width>
void paint(Graphics& ctx,const char (&rows)[Height][Width]){
    static_assert((Width-1)*2==Height);
    constexpr char keys[]="oighmscvabtwupfrnjkd";
    constexpr unsigned rgb[]{
        0x29202e,0x563632,0x99673f,0x603a45,0x996253,0xd89c55,0xf6ce82,0xffefbe,
        0x142235,0x20506b,0x78b6c8,0xf5ffff,0xabc3cf,0xffdaba,0xffebd7,
        0xec9385,0xa0464a,0x175450,0x399683,0xbb8175};
    static_assert(sizeof(keys)==std::size(rgb)+1);
    for(int y=0;y<int(Height);++y)for(int x=0;x<int(Width)-1;++x){
        const char* color=std::strchr(keys,rows[y][x]);
        if(!color || !*color)continue;
        SolidBrush ink(Color(0xff000000|rgb[color-keys]));
        ctx.FillRectangle(&ink,x,y,1,1);
        ctx.FillRectangle(&ink,int(Height)-1-x,y,1,1);
    }
}
}
