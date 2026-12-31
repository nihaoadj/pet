#pragma once
#pragma pack(push, 1)
struct Entry {
    BYTE width, height, colors, reserved;
    WORD planes, bits;
    DWORD bytes, offset;
};
#pragma pack(pop)

template<class Paint,size_t Count> bool icon(const char* filename,Paint paint,const int (&sizes)[Count]) {
    const WORD header[] = {0,1,WORD(Count)};
    Entry entries[Count]{};
    std::vector<BYTE> content;
    int i = 0;
    for (int n : sizes) {
        Bitmap image(n,n,PixelFormat32bppPARGB);
        Graphics g(&image);
        paint(g,n);
        IStream* stream = nullptr;
        if (FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream))) return false;
        if (image.Save(stream,&png) != Ok) { stream->Release(); return false; }
        HGLOBAL mem{};
        GetHGlobalFromStream(stream,&mem);
        STATSTG stat{};
        stream->Stat(&stat,STATFLAG_NONAME);
        DWORD length = stat.cbSize.LowPart;
        auto* data = static_cast<BYTE*>(GlobalLock(mem));
        entries[i++] = {BYTE(n),BYTE(n),0,0,1,32,length,
                        DWORD(sizeof(header)+sizeof(entries)+content.size())};
        content.insert(content.end(),data,data+length);
        GlobalUnlock(mem);
        stream->Release();
    }
    FILE* file = std::fopen(filename,"wb");
    if (!file) return false;
    bool ok = std::fwrite(header,sizeof(header),1,file) && std::fwrite(entries,sizeof(entries),1,file)
            && std::fwrite(content.data(),content.size(),1,file);
    return std::fclose(file)==0 && ok;
}

template<class Paint> bool icon(const char* filename,Paint paint) {
    constexpr int sizes[]{16,24,32,48,64,256};
    return icon(filename,paint,sizes);
}

