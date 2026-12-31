#pragma once
#include "../src/garden/model.h"
#include <fstream>
#include <map>
#include <sstream>
#include <tuple>

// Preview-only GLB export. All surfaces come from the same standing pose
// as the Win32 pet, including the parts hidden by its depth buffer.
namespace garden {
inline bool exportStandingModel(const CLSID& png) {
    Gdiplus::Bitmap source(L"resources/garden/emma.png");
    Model model;
    model.init(source);
    if(!model.ready())return false;
    auto atlas=model.texels();
    for(auto& rgb:atlas)rgb|=0xff000000;
    // Reserve an unused white swatch for solid material colors.
    for(int y=0;y<14;y++)for(int x=0;x<14;x++)atlas[y*Model::texWidth+x]=0xffffffff;
    Gdiplus::Bitmap image(Model::texWidth,Model::texHeight,Model::texWidth*4,
                          PixelFormat32bppARGB,reinterpret_cast<BYTE*>(atlas.data()));
    IStream* stream=nullptr;
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream)))return false;
    STATSTG stat{};
    if(image.Save(stream,&png)!=Gdiplus::Ok || FAILED(stream->Stat(&stat,STATFLAG_NONAME))) {
        stream->Release();return false;
    }
    std::vector<char> pixels(stat.cbSize.LowPart);
    ULONG count=0;
    bool ok=SUCCEEDED(stream->Seek({},STREAM_SEEK_SET,nullptr)) &&
            SUCCEEDED(stream->Read(pixels.data(),ULONG(pixels.size()),&count))&&count==pixels.size();
    stream->Release();
    if(!ok)return false;

    struct Point { P p,normal; V uv; P color; };
    static_assert(sizeof(Point)==44);
    std::vector<Point> vertices;
    std::vector<unsigned> indices;
    std::map<std::tuple<float,float,float,float,float,unsigned>,unsigned> lookup;
    P lo{10,10,10},hi{-10,-10,-10};
    auto add=[&](Model::Vertex v,unsigned rgb) {
        auto key=std::make_tuple(v.x,v.y,v.z,v.u,v.v,rgb);
        auto [it,inserted]=lookup.emplace(key,unsigned(vertices.size()));
        if(!inserted)return it->second;
        P p=P{v.x-95,483-v.y,v.z}*.0036f;
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        V uv=rgb?V{6.5f/Model::texWidth,6.5f/Model::texHeight}:
                 V{(v.u+.5f)/Model::texWidth,(v.v+.5f)/Model::texHeight};
        auto linear=[&](int shift){
            float value=rgb?float((rgb>>shift)&255)/255.f:1.f;
            return std::pow(value*std::clamp(.55f+.46f*v.h,0.f,1.f),2.2f);
        };
        vertices.push_back({p,{},uv,{linear(16),linear(8),linear(0)}});
        return it->second;
    };
    for(const auto& tri:model.standingMesh()) {
        // Convert Y-down raster winding into glTF's right-handed Y-up space.
        unsigned i=add(tri.a,tri.material),j=add(tri.c,tri.material),k=add(tri.b,tri.material);
        P n=(vertices[j].p-vertices[i].p).cross(vertices[k].p-vertices[i].p);
        float area=n.x*n.x+n.y*n.y+n.z*n.z;
        if(area<1.e-20f)continue;
        n=n*(1/std::sqrt(area));
        for(unsigned id:{i,j,k}) {
            indices.push_back(id);
            vertices[id].normal=vertices[id].normal+n;
        }
    }
    for(auto& v:vertices) {
        auto n=v.normal.normal();
        v.normal=n.x*n.x+n.y*n.y+n.z*n.z>.98f?n:P{0,1,0};
    }
    const unsigned vb=unsigned(vertices.size()*sizeof(Point)),ib=unsigned(indices.size()*4);
    const unsigned blob=vb+ib+unsigned((pixels.size()+3)&~size_t(3));
    auto vec=[](P p){
        std::ostringstream out;out.precision(9);
        out<<'['<<p.x<<','<<p.y<<','<<p.z<<']';return out.str();
    };
    std::ostringstream json;
    json<<R"({"asset":{"version":"2.0","generator":"Garden desktop pet"},"scene":0,)"
        <<R"("scenes":[{"nodes":[0]}],"nodes":[{"name":"Gardener standing","mesh":0}],)"
        <<R"("meshes":[{"primitives":[{"attributes":{"POSITION":0,"NORMAL":1,"TEXCOORD_0":2,"COLOR_0":3},"indices":4,"material":0}]}],)"
        <<R"("materials":[{"doubleSided":true,"pbrMetallicRoughness":{"baseColorTexture":{"index":0},"metallicFactor":0,"roughnessFactor":0.82}}],)"
        <<R"("textures":[{"source":0}],"images":[{"mimeType":"image/png","bufferView":2}],)"
        <<R"("buffers":[{"byteLength":)"<<blob<<R"(}],"bufferViews":[)"
        <<R"({"buffer":0,"byteStride":44,"target":34962,"byteLength":)"<<vb<<"},"
        <<R"({"buffer":0,"target":34963,"byteOffset":)"<<vb<<R"(,"byteLength":)"<<ib<<"},"
        <<R"({"buffer":0,"byteOffset":)"<<vb+ib<<R"(,"byteLength":)"<<pixels.size()<<"}],"
        <<R"("accessors":[)";
    const int offsets[]{0,12,24,32};
    for(int i=0;i<4;++i) {
        json<<R"({"bufferView":0,"componentType":5126,"byteOffset":)"<<offsets[i]
            <<R"(,"count":)"<<vertices.size()<<R"(,"type":"VEC)"<<(i==2?2:3)<<'"';
        if(!i)json<<R"(,"min":)"<<vec(lo)<<R"(,"max":)"<<vec(hi);
        json<<"},";
    }
    json<<R"({"bufferView":1,"componentType":5125,"type":"SCALAR","count":)"<<indices.size()<<"}]}";
    auto header=json.str();
    while(header.size()%4)header+=' ';
    std::ofstream out("build/Gardener.glb",std::ios::binary);
    auto write=[&](const void* data,size_t n){out.write(static_cast<const char*>(data),n);};
    unsigned h=unsigned(header.size());
    const unsigned start[]{0x46546c67,2,28+h+blob,h,0x4e4f534a};
    const unsigned bin[]{blob,0x004e4942};
    write(start,sizeof(start));write(header.data(),h);write(bin,sizeof(bin));
    write(vertices.data(),vb);write(indices.data(),ib);
    pixels.resize(blob-vb-ib);write(pixels.data(),pixels.size());
    out.close();
    return bool(out);
}
}
