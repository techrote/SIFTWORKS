// SPDX-License-Identifier: GPL-3.0-only
// Independent off-screen Win32/console agreement for the fictional section picture.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
static std::vector<std::string> actualText;
static int WINAPI recordText(HDC dc,LPCSTR t,int n,LPRECT r,UINT flags){
    actualText.emplace_back(t,n<0?strlen(t):size_t(n));
    return ::DrawTextA(dc,t,n,r,flags);
}
#define DrawTextA recordText
#include "app/windows.cpp"
#undef DrawTextA
using Triple=std::array<std::uint64_t,3>;
static unsigned checks=0;
static void require(bool pass,const std::string& why){++checks;if(!pass)throw std::runtime_error(why);}
static std::string str(Triple t){return std::to_string(t[0])+"/"+std::to_string(t[1])+"/"+std::to_string(t[2]);}
static bool has(const std::string& s,const std::string& q){return s.find(q)!=std::string::npos;}
static std::string read(const char* p){std::ifstream f(p);return {std::istreambuf_iterator<char>(f),{}};}
static std::string saveText(const Session& s){std::ostringstream out;s.save(out);return out.str();}
static void qualify(const char* save,const char* transcript){
    bool legacy=false;
    std::ifstream input(save); auto s=Session::load(input,legacy);
    require(!legacy,"canonical session");
    const auto original=saveText(s), cli=read(transcript);
    require(original==read(save),"CLI canonical save round trip");
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=420;
    info.bmiHeader.biHeight=-700;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;
    HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    require(dc&&bitmap&&bits,"offscreen DIB");
    auto old=SelectObject(dc,bitmap);
    RECT card{0,0,420,700};actualText.clear();chamber(dc,card,s);
    auto gui=[&](const std::string& t){return std::find(actualText.begin(),actualText.end(),t)!=actualText.end();};
    if(!s.field()){
        require(has(cli,"Field off: no projected weights; uniform legacy launch."),"CLI off");
        require(gui("VIRTUAL CHAMBER"),"native off");
        require(!gui("Section input L/N/R"),"no stale graph label");
    }else{
        const auto& f=*s.field();int span=2*int(f.spec.radius)+1;
        auto n=s.fieldColumns().size();
        std::vector<Triple> columns(n);
        // Independently allocate each strip's units with quotient/remainder,
        // using a running remainder rather than production's per-column predicate.
        for(int strip=0;strip<span;++strip){
            Triple units{};
            for(auto& site:f.sites)if(site.x==strip-int(f.spec.radius))
                for(int d=0;d<3;++d)units[d]+=site.directions[d];
            size_t a=strip*n/span,b=std::min(n,std::max(a+1,(strip+1)*n/span));
            for(int d=0;d<3;++d){
                auto remainder=units[d]%(b-a);
                for(size_t x=a;x<b;++x){
                    columns[x][d]+=units[d]/(b-a);
                    if(remainder){++columns[x][d];--remainder;}
                }
            }
        }
        require(columns==s.fieldColumns(),"independent column allocation");
        Triple total{},other{};std::vector<Triple> ranges(s.regions().size());
        for(size_t x=0;x<n;++x)for(int d=0;d<3;++d){
            total[d]+=columns[x][d];bool assigned=false;
            for(size_t j=0;j<s.regions().size();++j){auto b=s.regions()[j];
                if(int(x)>=b.begin&&int(x)<b.end){ranges[j][d]+=columns[x][d];assigned=true;}
            }
            if(!assigned)other[d]+=columns[x][d];
        }
        require(total==f.directions,"conservation from independent table");
        require(has(cli,"Projected launch weights L/N/R (model input, not arrival counts) "+str(total)),"CLI total");
        require(gui("L/N/R "+str(total)),"native total");
        for(size_t j=0;j<ranges.size();++j){auto b=s.regions()[j];
            auto row="["+std::to_string(b.begin)+","+std::to_string(b.end)+") "+str(ranges[j]);
            require(has(cli,"Region "+row),"CLI section "+row);
            require(gui(row),"native section "+row);
        }
        require(has(cli,"Unassigned columns "+str(other)),"CLI unassigned");
        require(gui("Other "+str(other)),"native unassigned");
        require(has(cli,"Actual accepted cells: removed "+std::to_string(s.lab().ledger().acceptedEtch)+", film "+std::to_string(s.lab().ledger().acceptedFilm)),"CLI accepted distinct");
        std::uint64_t peak=0;for(auto c:columns)peak=std::max(peak,c[0]+c[1]+c[2]);
        require(gui(peak?"Input weights, not arrivals":"Dark: no projected weight"),"native semantic label");
        require(has(cli,"Dark field: no projected launch weight.")==!peak,"CLI dark label");
        auto map=fieldMap(card,f);int gx=10,gy=map.bottom+100,w=400,gh=32;
        constexpr COLORREF colors[]={RGB(104,167,235),RGB(85,218,165),RGB(244,176,86)};
        for(size_t x=0;x<n;++x){
            int left=gx+int(x*w/n),right=gx+int((x+1)*w/n);
            if(left==right)continue;
            for(int y=0;y<gh;++y){
                COLORREF expected=RGB(15,19,26);std::uint64_t sum=0;
                for(int d=0;d<3&&peak;++d){sum+=columns[x][d];if(y>=gh-int(sum*gh/peak)){expected=colors[d];break;}}
                require(GetPixel(dc,(left+right-1)/2,gy+y)==expected,"native graph color");
            }
        }
    }
    require(saveText(s)==original,"offscreen rendering read-only");
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
}
int main(int argc,char** argv){
    try{if(argc!=3)throw std::runtime_error("usage: witness save cli-transcript");qualify(argv[1],argv[2]);std::cout<<checks<<" native checks passed\n";return 0;}
    catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<" checks: "<<e.what()<<"\n";return 1;}
}
