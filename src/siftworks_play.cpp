// GPL-3.0-only. Standalone Windows interface; the Granularity solver owns all grain positions.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "siftworks.h"
#include "fatal.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr float frameDt = 1.f / 60.f;
struct Machine {
    sift::Room room = sift::splitHopper();
    Sim sim;
    SimParams params;
    sift::Run run;
    std::vector<ParticleSample> particles;
    unsigned tick = 0;
    bool paused = true, cutaway = true, staged=false, sieve=false, reclaim=false;
    Machine() { sim.load(room.scene, true); reset(); }
    void reset() {
        sim.reset(); sift::roomParams(room.scene, params); run.reset(room.stock,staged,sieve,reclaim);
        tick = 0; paused = true; sim.snapshot(particles);
    }
    void switchRoom(int next){if((reclaim?3:sieve?2:staged?1:0)==next)return;staged=next==1;sieve=next>=2;reclaim=next==3;room=reclaim?sift::reclaimHouse():sieve?sift::screenHouse():staged?sift::transferHall():sift::splitHopper();sim.load(room.scene,true);reset();}
    bool ended() const { return run.phase == sift::Phase::Complete || run.phase == sift::Phase::Failed; }
    void key(WPARAM k) {
        switch (k) {
        case 'Q': run.target.angle = sieve?.12f:sift::tilt; break;
        case 'W': run.target.angle = 0; run.target.shaker=0; break;
        case 'E': run.target.angle = sieve?-sift::screenTilt:-sift::tilt; run.target.shaker=0; break;
        case '5': if(sieve) {run.target.shaker=run.target.shaker==1?0:1;run.target.angle=0;} else if(staged) run.target.discharge[0]=run.target.discharge[0]>.5f?0:1; break;
        case '6': if(sieve) {run.target.shaker=run.target.shaker==2?0:2;run.target.angle=0;} else if(staged) run.target.discharge[1]=run.target.discharge[1]>.5f?0:1; break;
        case '1': run.target.gate[0] = run.target.gate[0] > .9f ? 0 : 1; break;
        case '2': run.target.gate[1] = run.target.gate[1] > .9f ? 0 : 1; break;
        case '3': run.target.gate[0] = run.target.gate[0] > .1f ? 0 : .40f; break;
        case '4': run.target.gate[1] = run.target.gate[1] > .1f ? 0 : .40f; break;


        case VK_F1: switchRoom(false);break;
        case VK_F2: switchRoom(true);break;
        case VK_F3: switchRoom(2);break;
        case 'V': if(sieve)switchRoom(reclaim?2:3);break;
        case '7': if(reclaim)run.target.reclaimOpen=!run.target.reclaimOpen;break;
        case '8': if(reclaim)run.target.reclaimShake=!run.target.reclaimShake;break;
        case VK_SPACE: paused = !paused; break;
        case VK_TAB: cutaway = !cutaway; break;
        case 'R': reset(); break;
        }
    }
    void advance() {
        if (paused || ended()) return;
        run.step(params, frameDt); sim.step(params, room.scene.substeps); ++tick;
        if (tick % 4 == 0) sim.snapshot(particles);
        if (tick % 12 == 0) run.observe(particles, .2f);
    }
};
struct Image {
    HDC dc = nullptr; HBITMAP bm = nullptr; HGDIOBJ previous = nullptr;
    std::uint32_t* pixels = nullptr; int w, h;
    Image(int width, int height): w(width), h(height) {
        BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth=w;
        bi.bmiHeader.biHeight=-h; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr); bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,reinterpret_cast<void**>(&pixels),nullptr,0);
        if (!dc || !bm || !pixels) throw std::runtime_error("Cannot create viewport");
        previous=SelectObject(dc,bm);
    }
    ~Image(){if(dc&&previous)SelectObject(dc,previous); if(bm)DeleteObject(bm); if(dc)DeleteDC(dc);}
    Image(const Image&)=delete;
    void rect(int x,int y,int width,int height,COLORREF color) {
        RECT r{x,y,x+width,y+height}; HBRUSH b=CreateSolidBrush(color); FillRect(dc,&r,b); DeleteObject(b);
    }
    void outline(std::initializer_list<POINT> p,COLORREF color,COLORREF edge) {
        auto b=CreateSolidBrush(color); auto pen=CreatePen(PS_SOLID,1,edge);
        auto ob=SelectObject(dc,b), op=SelectObject(dc,pen); Polygon(dc,p.begin(),int(p.size()));
        SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(pen);
    }
    void line(POINT a,POINT b,COLORREF color,int width=1) {
        auto pen=CreatePen(PS_SOLID,width,color); auto op=SelectObject(dc,pen);
        MoveToEx(dc,a.x,a.y,nullptr);LineTo(dc,b.x,b.y);SelectObject(dc,op);DeleteObject(pen);
    }
    void text(int x,int y,const std::wstring& s,COLORREF color,int size=15,bool bold=false) {
        HFONT f=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto prev=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
        TextOutW(dc,x,y,s.c_str(),int(s.size()));SelectObject(dc,prev);DeleteObject(f);
    }
    void particle(int x,int y,int radius,const float* c,float variation) {
        if (x+radius<0||x-radius>=w||y+radius<0||y-radius>=h) return;
        const float inv=1.f/std::max(1,radius);
        for (int dy=std::max(-radius,-y);dy<=std::min(radius,h-1-y);++dy)
            for (int dx=std::max(-radius,-x);dx<=std::min(radius,w-1-x);++dx) {
                float a=dx*inv,b=dy*inv,d=a*a+b*b;if(d>1.f)continue;
                float l=(.48f+.52f*std::max(0.f,.80f*std::sqrt(1.f-d)-.3f*a-.45f*b))*variation;
                auto sat=[&](float v){return unsigned(std::clamp(v*l*255.f,0.f,255.f));};
                pixels[size_t(y+dy)*w+x+dx]=(sat(c[0])<<16)|(sat(c[1])<<8)|sat(c[2]);
            }
    }
    bool save(const char* path) {
        GdiFlush(); BITMAPFILEHEADER f{}; BITMAPINFOHEADER b{};
        b.biSize=sizeof(b); b.biWidth=w;b.biHeight=-h;b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;b.biSizeImage=DWORD(size_t(w)*h*4);
        f.bfType=0x4d42;f.bfOffBits=sizeof(f)+sizeof(b);f.bfSize=f.bfOffBits+b.biSizeImage;
        std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<char*>(&f),sizeof(f));out.write(reinterpret_cast<char*>(&b),sizeof(b));
        out.write(reinterpret_cast<char*>(pixels),b.biSizeImage);return bool(out);
    }
};
struct View {
    int w,h; bool cut; float height;
    float pitch() const {return cut?.68f:.53f;}
    float scale() const {return std::min((w-70.f)/3.78f,(h-306.f)/(height+1.36f*pitch()));}
    POINT project(Vec3 p) const {
        float s=scale(), a=cut?.42f:.60f, b=pitch();
        return {LONG(w*.5f+s*(p.x+a*p.z)), LONG(h-186.f+s*(b*(p.z-.68f)-p.y))};
    }
    float depth(Vec3 p) const {return p.z+.21f*p.y-.12f*p.x;}
};
std::wstring percent(float v) {return std::to_wstring(int(std::lround(v*100.f)))+L"%";}
std::wstring seconds(float v) {wchar_t buf[32]{};swprintf_s(buf,L"%.1f s",v);return buf;}
void render(Image& im,const Machine& m) {
    const int w=im.w,h=im.h; View v{w,h,m.cutaway,m.room.scene.boxMax.y};auto p=[&](float x,float y,float z){return v.project({x,y,z});};
    im.rect(0,0,w,h,RGB(14,19,22));
    im.outline({p(-1.43f,0,-.68f),p(1.43f,0,-.68f),p(1.43f,0,.68f),p(-1.43f,0,.68f)},RGB(34,43,47),RGB(72,90,95));
    for(float x=-1.4f;x<1.43f;x+=.14f)im.line(p(x,0,-.68f),p(x,0,.68f),RGB(42,53,57));
    for(float z=-.65f;z<.68f;z+=.17f)im.line(p(-1.43f,0,z),p(1.43f,0,z),RGB(42,53,57));
    constexpr COLORREF stockColors[]={RGB(240,178,59),RGB(92,169,239)};
    for(int i=0;i<2;++i) {
        auto b=m.sieve?sift::sieveBins[i]:m.staged?sift::finalBins[i]:sift::bins[i];auto color=i?RGB(26,64,94):RGB(86,63,25);
        float floor=m.reclaim?sift::reclaimLift:0.f;
        im.outline({p(b.left,floor,b.front),p(b.right,floor,b.front),p(b.right,floor,b.back),p(b.left,floor,b.back)},color,stockColors[i]);
        im.line(p(b.left,floor+.003f,b.front),p(b.right,floor+.003f,b.back),stockColors[i]);
        if(m.reclaim&&i==1)im.outline({p(b.left,0,b.front),p(b.right,0,b.front),p(b.right,0,b.back),p(b.left,0,b.back)},RGB(86,63,25),stockColors[0]);
    }
    // The cutaway omits only selected foreground CAST FRAME grains from drawing;
    // all contacts remain live. No stock or actuator is ever omitted.
    std::vector<const ParticleSample*> ordered;ordered.reserve(m.particles.size());
    for(auto& g:m.particles) {
        if(g.material>=unsigned(m.room.scene.matCount))continue;
        if(m.cutaway&&g.material==2&&g.position.y>.012f&&(g.position.z>.32f||(g.position.y>1.17f&&std::abs(g.position.z)<.015f)))continue;
        ordered.push_back(&g);
    }
    std::sort(ordered.begin(),ordered.end(),[&](auto a,auto b){return v.depth(a->position)<v.depth(b->position);});
    GdiFlush();
    for(auto g:ordered) {
        const auto q=v.project(g->position);const auto& c=m.room.scene.mat[g->material].color;
        float variation=.90f+.19f*float((g->id*37)%61)/60.f;
        im.particle(q.x,q.y,std::max(1,int(v.scale()*g->radius+.7f)),c,variation);
    }
    // Leaders correspond to real receiver footprints and physical gate position; stock colors are semantic.
    for(int i=0;i<2;++i) {
        const auto b=m.sieve?sift::sieveBins[i]:m.staged?sift::finalBins[i]:sift::bins[i];auto q=p((b.left+b.right)*.5f,b.top+.035f+(m.reclaim?sift::reclaimLift:0),b.back);
        im.line({q.x,q.y},{q.x,q.y-22},stockColors[i],2);
        im.text(q.x-42,q.y-41,m.sieve?(i?L"REJECT":L"FINES"):(i?L"EAST BIN":L"WEST BIN"),stockColors[i],14,true);
        if(m.staged){
            const auto b=sift::raised(sift::bins[i]);
            auto label=p(i?b.right+.10f:b.left-.10f,b.top+.03f,b.back-.10f);
            im.text(label.x+(i?0:-105),label.y-14,i?L"BUFFER 6":L"BUFFER 5",stockColors[i],14,true);
        }
    }
    if(m.reclaim){auto q=p(.86f,.12f,.46f);im.text(q.x-42,q.y,L"RECLAIM",stockColors[0],14,true);}
    im.rect(0,0,w,93,RGB(22,31,36));im.line({0,92},{w,92},RGB(74,94,101));
    im.text(18,10,m.reclaim?L"SIFTWORKS  /  SCREEN HOUSE - REWORK":m.sieve?L"SIFTWORKS  /  SCREEN HOUSE":m.staged?L"SIFTWORKS  /  TRANSFER HALL":L"SIFTWORKS  /  SPLIT HOPPER",RGB(224,236,237),23,true);
    im.text(18,39,m.sieve?L"Q Rock / W Level+stop / E Dump rejects      1 / 2 Feed      3 / 4 Meter 40%":L"Q / W / E   Tilt west / level / east      1 / 2   Full gate toggle      3 / 4   Meter 40%",RGB(164,188,192),15);
    im.text(18,63,m.reclaim?L"Space Pause   Tab View   R Retry   V New standard   7 Open reclaim   8 Shake reclaim   5/6 Main drive":m.sieve?L"Space Run/pause   Tab View   R Retry   F1 Hopper   F2 Transfer   F3 Screen   5/6 Shake   V New rework batch":L"Space Run/pause   Tab View   R Retry   F1 Hopper   F2 Transfer   F3 Screen   5/6 Discharge",RGB(164,188,192),15);
    const int y=h-164;im.rect(0,y,w,164,RGB(22,31,36));im.line({0,y},{w,y},RGB(74,94,101));
    const auto& r=m.run;
    std::wstring phase=r.phase==sift::Phase::Complete?L"ORDER FULFILLED / R TO RETRY":r.phase==sift::Phase::Failed?L"ORDER FAILED / R TO RETRY":
        !r.valid?L"INVALID READBACK":m.paused?L"PAUSED / SET ACTUATORS":r.phase==sift::Phase::Ready?L"READY / CHOOSE CHUTE":L"SORTING LIVE STOCK";
    const auto resultColor=r.phase==sift::Phase::Complete?RGB(101,222,159):r.phase==sift::Phase::Failed||!r.valid?RGB(255,110,90):RGB(233,207,145);
    im.text(18,y+8,phase,resultColor,18,true);
    im.text(w-232,y+10,L"TIME   "+seconds(std::max(0.f,(m.staged||m.sieve?64.f:sift::roundSeconds)-r.elapsed))+L" REMAIN",RGB(196,218,222),14,true);
    if(m.sieve)im.text(w/2-62,y+12,m.reclaim?L"REWORK <= 2% WRONG":L"WRONG SIZE <= 2%",RGB(233,207,145),14,true);
    int column=(w-56)/2;
    for(int i=0;i<2;++i) {
        int x=18+i*(column+20);const auto c=r.counts[i];const auto n=r.charge[i];auto color=stockColors[i];
        im.rect(x,y+36,column,111,RGB(32,44,49));
        im.text(x+10,y+43,m.sieve?(i?L"COARSE 46 mm  ->  REJECT":L"FINES 16 mm  ->  UNDER SCREEN"):(i?L"02   COBALT GRIT  ->  EAST":L"01   CITRON SAND  ->  WEST"),color,15,true);
        im.text(x+10,y+65,L"Settled "+std::to_wstring(c.correct)+L" / "+std::to_wstring(n)+L"   (goal "+std::to_wstring(r.quota(i))+L")",RGB(225,234,235),14);
        int bar=column-20;im.rect(x+10,y+86,bar,6,RGB(56,74,80));
        im.rect(x+10,y+86,int(bar*(n?float(c.correct)/n:0)),6,color);
        int goal=x+10+int(bar*.82f);im.line({goal,y+84},{goal,y+94},RGB(235,239,231),2);
        im.text(x+10,y+98,m.sieve?L"Resting rack "+std::to_wstring(c.buffer)+L"   In feed "+std::to_wstring(c.hopper):m.staged?L"Feed "+percent(r.actuators.at.gate[i])+L" Held "+std::to_wstring(c.hopper)+L"  Buffer "+std::to_wstring(c.buffer)+L" + "+std::to_wstring(c.bufferWrong)+L" wrong   Out "+percent(r.actuators.at.discharge[i]):L"Gate "+percent(r.actuators.at.gate[i])+L" / target "+percent(r.target.gate[i])+L"   Held "+std::to_wstring(c.hopper),RGB(176,200,204),14);
        im.text(x+10,y+121,L"Wrong "+std::to_wstring(c.wrong)+L"   Spill "+std::to_wstring(c.spill)+L"   Moving "+std::to_wstring(c.moving)+(m.staged?L"   Bypass "+std::to_wstring(c.bypass):m.reclaim?L"   Reclaimed "+std::to_wstring(c.recovered)+L"   Bypass "+std::to_wstring(c.bypass):L""),c.wrong*(m.sieve?50u:10u)>n?RGB(255,124,100):RGB(176,200,204),14);
    }
    const auto tiltName=[](float a){return a>.07f?L"WEST":a<-.07f?L"EAST":L"LEVEL";};
    im.text(16,102,m.sieve?L"SCREEN 22 mm slots  /  "+std::wstring(tiltName(r.actuators.at.angle))+L"  /  DRIVE "+(r.target.shaker==2?L"BOOST":r.target.shaker==1?L"GENTLE":L"OFF")+L"  /  TARGET "+tiltName(r.target.angle):L"CHUTE "+std::wstring(tiltName(r.actuators.at.angle))+L"  /  TARGET "+tiltName(r.target.angle),RGB(168,207,207),14,true);
    if(m.reclaim)im.text(16,124,L"RECLAIM SHUTTER "+percent(r.actuators.reclaimTravel)+L"  /  DRIVE "+(r.actuators.reclaimStrength>.02f?L"ON":L"OFF"),RGB(240,178,59),14,true);
    im.text(w-224,102,m.cutaway?L"CUTAWAY (COLLISIONS INTACT)":L"FULL MACHINE",RGB(137,168,173),13);
}
struct Window {
    Machine m;
    std::chrono::steady_clock::time_point last=std::chrono::steady_clock::now();
    double budget=0;
    void update(){
        auto now=std::chrono::steady_clock::now();
        budget+=std::min(.1,std::chrono::duration<double>(now-last).count());last=now;
        if(m.paused||m.ended()){budget=0;return;}
        for(int i=0;i<2&&budget>=frameDt;++i,budget-=frameDt)m.advance();
        budget=std::min(budget,double(frameDt));
    }
};
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCREATE)SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
    auto v=reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));if(!v)return DefWindowProcW(hwnd,msg,wp,lp);
    try {
        switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{RECT rc{};GetClientRect(hwnd,&rc);PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);
            if(rc.right>=700&&rc.bottom>=500){Image im(rc.right,rc.bottom);render(im,v->m);BitBlt(dc,0,0,im.w,im.h,im.dc,0,0,SRCCOPY);}EndPaint(hwnd,&ps);return 0;}
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={860,660};return 0;
        case WM_TIMER:v->update();InvalidateRect(hwnd,nullptr,FALSE);return 0;
        case WM_KEYDOWN:
            if(!(lp&(1LL<<30))){if(wp==VK_ESCAPE)DestroyWindow(hwnd);else v->m.key(wp);InvalidateRect(hwnd,nullptr,FALSE);}return 0;
        case WM_KILLFOCUS:v->m.paused=true;return 0;
        case WM_DESTROY:KillTimer(hwnd,1);PostQuitMessage(0);return 0;
        }
    }catch(const std::exception& e){MessageBoxA(hwnd,e.what(),"SIFTWORKS error",MB_OK|MB_ICONERROR);DestroyWindow(hwnd);return 0;}
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int transferWitness(){
    setFatalQuiet(true);
    Machine m; m.key(VK_F2); Image im(1280,900);
    auto capture=[&](const char* path){render(im,m);if(!im.save(path))throw std::runtime_error("Cannot save actual render");};
    auto frames=[&](unsigned n){for(unsigned i=0;i<n&&!m.ended();++i)m.advance();};
    std::ofstream out("sift-transfer.txt");
    bool accounting=true;
    auto report=[&](const char* key){
        out<<key<<" t="<<m.tick<<" phase="<<int(m.run.phase)<<" valid="<<m.run.valid<<" bad="<<m.sim.stats().badParticles;
        for(unsigned i=0;i<2;++i){auto c=m.run.counts[i];accounting&=(c.correct+c.wrong+c.hopper+c.spill+c.moving+c.buffer+c.bufferWrong+c.bypass==m.room.stock[i]);out<<" [buffer="<<c.buffer<<" bufferWrong="<<c.bufferWrong<<" accepted="<<c.correct<<" wrong="<<c.wrong<<" hopper="<<c.hopper<<" moving="<<c.moving<<" spill="<<c.spill<<" bypass="<<c.bypass<<"]";}
        out<<"\n";out.flush();
    };
    capture("transfer-ready.bmp");
    m.key('Q');m.key(VK_SPACE);frames(48);m.key('1');frames(720);m.key('1');
    m.key('E');frames(48);m.key('2');frames(900);m.key('2');frames(120);
    report("held");capture("transfer-held.bmp");
    bool buffered=m.run.valid&&m.run.counts[0].buffer>2400&&m.run.counts[1].buffer>2400&&m.run.counts[0].correct==0&&m.run.counts[1].correct==0&&!m.ended();
    m.key('5');frames(600);report("west discharge");capture("transfer-west.bmp");
    bool independent=m.run.counts[0].correct>2400&&m.run.counts[1].buffer>2400&&m.run.counts[1].correct==0;
    m.key('6');frames(720);report("completed");capture("transfer-complete.bmp");
    bool success=m.run.phase==sift::Phase::Complete&&m.run.valid&&!m.sim.stats().badParticles;
    m.key('R');report("reset");bool reset=m.paused&&m.tick==0&&m.run.counts[0].hopper==2925&&m.run.counts[1].hopper==2925&&m.run.target.discharge[0]==0;
    m.key(VK_F1);bool original=!m.staged&&m.room.scene.grips.size()==3; m.key(VK_F2);bool restored=m.staged&&m.room.scene.grips.size()==5;
    m.key('Q');m.key('5');m.key(VK_SPACE);frames(65);m.key('1');frames(900);
    report("premature");capture("transfer-bypass.bmp");
    bool bypass=m.run.valid&&m.run.counts[0].bypass>2400&&m.run.counts[0].correct==0&&m.run.counts[1].hopper==2925&&!m.ended();
    frames(3000);report("deadline");capture("transfer-failed.bmp");
    bool failed=m.run.phase==sift::Phase::Failed&&m.run.counts[0].correct==0&&m.run.valid;
    out<<"bypass check "<<bypass<<" deadline failed "<<failed<<" accounting "<<accounting<<"\n";
    out<<"checks "<<buffered<<" "<<independent<<" "<<success<<" "<<reset<<" "<<original<<" "<<restored<<"\n";
    return buffered&&independent&&success&&reset&&original&&restored&&bypass&&failed&&accounting?0:5;
}
int shakeWitness(){
    setFatalQuiet(true); Machine m; m.key(VK_F3); Image im(1280,850);
    std::ofstream out("shake-witness.txt"); bool accounting=true;
    auto frames=[&](unsigned n){for(unsigned i=0;i<n&&!m.ended();++i)m.advance();};
    auto report=[&](const char* label,const char* file){
        out<<label<<" tick="<<m.tick<<" bad="<<m.sim.stats().badParticles<<" phase="<<int(m.run.phase);
        for(unsigned i=0;i<2;++i){auto c=m.run.counts[i];accounting&=m.run.valid&&c.correct+c.wrong+c.hopper+c.spill+c.moving+c.buffer==m.room.stock[i];
            out<<" [rack="<<c.buffer<<" accepted="<<c.correct<<" wrong="<<c.wrong<<" spill="<<c.spill<<" moving="<<c.moving<<"]";}
        out<<std::endl;render(im,m);if(!im.save(file))throw std::runtime_error("Cannot save actual render");
    };
    auto load=[&](){m.key(VK_SPACE);frames(48);m.key('1');m.key('2');frames(600);};
    load();report("clog baseline","shake-baseline.bmp");frames(420);report("static hold","shake-static.bmp");auto staticF=m.run.counts[0].correct;
    m.key('R');load();m.key('5');frames(300);m.key('5');frames(120);report("gentle","shake-gentle.bmp");auto gentleF=m.run.counts[0].correct;
    m.key('6');frames(180);report("boost active","shake-running.bmp");m.key('6');frames(120);report("boost stop","shake-boost.bmp");
    bool improved=gentleF>staticF&&m.run.counts[1].correct==0&&m.run.counts[1].wrong==0;
    m.key('E');frames(900);report("dispatch","shake-dispatch.bmp");bool win=m.run.phase==sift::Phase::Complete&&!m.sim.stats().badParticles;
    m.key('R');bool reset=!m.run.target.shaker&&m.run.actuators.shakeStrength==0;
    out<<"checks improved="<<improved<<" win="<<win<<" accounting="<<accounting<<" reset="<<reset<<std::endl;
    return improved&&win&&accounting&&reset?0:7;
}
int reclaimWitness(){
    setFatalQuiet(true);Machine m;m.key(VK_F3);m.key('V');Image im(1280,850);
    std::ofstream out("reclaim-witness.txt");bool accounting=true;
    auto frames=[&](unsigned n){for(unsigned i=0;i<n&&!m.ended();++i)m.advance();};
    auto report=[&](const char* key,const char* file){out<<key<<" t="<<m.tick<<" phase="<<int(m.run.phase)<<" bad="<<m.sim.stats().badParticles;
        for(unsigned i=0;i<2;++i){auto c=m.run.counts[i];accounting&=m.run.valid&&c.correct+c.wrong+c.hopper+c.spill+c.moving+c.buffer+c.bypass==m.room.stock[i];out<<" [correct="<<c.correct<<" wrong="<<c.wrong<<" reclaimed="<<c.recovered<<" bypass="<<c.bypass<<" moving="<<c.moving<<" spill="<<c.spill<<"]";}out<<std::endl;render(im,m);if(!im.save(file))throw std::runtime_error("capture");};
    m.key('E');m.key(VK_SPACE);frames(48);m.key('1');m.key('2');frames(1200);report("contaminated","reclaim-contaminated.bmp");
    auto wrong=m.run.counts[0].wrong;bool dirty=wrong*50>m.room.stock[0]&&!m.ended()&&m.run.counts[0].recovered==0;
    frames(180);report("closed control","reclaim-closed.bmp");bool closed=m.run.counts[0].recovered==0;
    m.key('7');m.key('8');frames(1200);report("shaking","reclaim-shaking.bmp");m.key('8');frames(900);report("reclaimed","reclaim-cleared.bmp");
    bool success=m.run.phase==sift::Phase::Complete&&m.run.counts[0].recovered>20&&m.run.counts[0].wrong<wrong&&m.sim.stats().badParticles==0;
    out<<"checks dirty="<<dirty<<" closed="<<closed<<" success="<<success<<" accounting="<<accounting<<std::endl;
    return dirty&&closed&&success&&accounting?0:8;
}
int sieveWitness(){
    setFatalQuiet(true);
    Machine m;m.key(VK_F3);Image im(1280,850);
    auto capture=[&](const char* path){render(im,m);if(!im.save(path))throw std::runtime_error("Cannot save actual render");};
    auto frames=[&](unsigned n){for(unsigned i=0;i<n&&!m.ended();++i)m.advance();};
    std::ofstream out("sieve-witness.txt");bool accounting=true;
    auto report=[&](const char* key){
        out<<key<<" t="<<m.tick<<" phase="<<int(m.run.phase)<<" valid="<<m.run.valid<<" bad="<<m.sim.stats().badParticles;
        for(unsigned i=0;i<2;++i){auto c=m.run.counts[i];accounting&=(c.correct+c.wrong+c.hopper+c.spill+c.moving+c.buffer==m.room.stock[i]);out<<" [rack="<<c.buffer<<" accepted="<<c.correct<<" wrong="<<c.wrong<<" hopper="<<c.hopper<<" moving="<<c.moving<<" spill="<<c.spill<<"]";}
        out<<"\n";out.flush();
    };
    capture("sieve-ready.bmp");m.key(VK_SPACE);frames(48);m.key('1');m.key('2');
    frames(600);report("screened");capture("sieve-screened.bmp");
    bool retained=m.run.valid&&m.run.counts[1].buffer>m.room.stock[1]*.7f&&m.run.counts[1].correct==0;
    m.key('Q');frames(120);m.key('W');frames(180);report("rocked");capture("sieve-rocked.bmp");
    m.key('E');frames(900);report("dump");capture("sieve-dump.bmp");
    bool win=m.run.phase==sift::Phase::Complete&&m.run.valid&&!m.sim.stats().badParticles;
    m.key('R');bool reset=m.paused&&m.tick==0&&m.run.counts[0].hopper==m.room.stock[0]&&m.run.counts[1].hopper==m.room.stock[1];
    m.key(VK_F1);bool first=!m.staged&&!m.sieve&&m.room.stock[0]==2925;
    m.key(VK_F2);bool second=m.staged&&m.room.scene.grips.size()==5;
    m.key(VK_F3);m.key('E');m.key(VK_SPACE);frames(48);m.key('1');m.key('2');frames(1200);
    report("early dump");capture("sieve-early.bmp");
    bool contrasted=m.run.valid&&m.run.counts[0].wrong*50>m.room.stock[0]&&!m.ended();
    frames(3000);report("deadline");capture("sieve-failed.bmp");
    out<<"checks "<<retained<<" "<<win<<" "<<reset<<" "<<first<<" "<<second<<" "<<contrasted<<" "<<accounting<<" failed="<<(m.run.phase==sift::Phase::Failed)<<"\n";
    return retained&&win&&reset&&first&&second&&contrasted&&accounting&&m.run.phase==sift::Phase::Failed?0:6;
}
int witness(){
    setFatalQuiet(true);
    Machine m; Image im(1280,820);
    auto capture=[&](const char* path){render(im,m);if(!im.save(path))throw std::runtime_error("Cannot save actual render");};
    auto frames=[&](unsigned n){for(unsigned i=0;i<n&&!m.ended();++i)m.advance();};
    capture("sift-ready.bmp");
    // Same input handlers as the real window: meter, pause, advance, toggle and reset.
    m.key('Q');m.key('3');m.key(VK_SPACE);frames(150);capture("sift-metered.bmp");
    auto partial=m.run.actuators.at.gate[0];auto heldBlue=m.run.counts[1].hopper;
    m.key(VK_SPACE);auto frozenTick=m.tick;frames(90);bool frozen=m.tick==frozenTick;
    capture("sift-paused.bmp");m.key('R');bool restored=m.paused&&m.tick==0&&m.run.counts[0].hopper==m.room.stock[0]&&m.run.counts[1].hopper==m.room.stock[1];
    m.key('Q');m.key(VK_SPACE);frames(48);m.key('1');frames(660);capture("sift-west.bmp");
    m.key('1');m.key('E');frames(48);m.key('2');frames(960);capture("sift-complete.bmp");
    bool complete=m.run.phase==sift::Phase::Complete&&m.run.valid&&m.sim.stats().badParticles==0;
    std::ofstream out("sift-view-witness.txt");
    out<<"partial="<<partial<<" opposite_held="<<heldBlue<<" pause_frozen="<<frozen<<" reset="<<restored<<"\n"
       <<"win="<<complete<<" ticks="<<m.tick<<" grains="<<m.particles.size()<<" accepted="<<m.run.counts[0].correct<<"/"<<m.run.counts[1].correct
       <<" wrong="<<m.run.counts[0].wrong<<"/"<<m.run.counts[1].wrong<<" spill="<<m.run.counts[0].spill<<"/"<<m.run.counts[1].spill<<" bad="<<m.sim.stats().badParticles<<"\n";
    m.key('R');m.key('E');m.key(VK_SPACE);frames(48);m.key('1');frames(720);m.key(VK_TAB);capture("sift-wrong.bmp");
    bool contrasted=m.run.valid&&m.run.counts[0].wrong>m.room.stock[0]*9/10&&m.run.counts[0].correct==0;
    out<<"wrong_side="<<contrasted<<" wrong_amber="<<m.run.counts[0].wrong<<" retained_blue="<<m.run.counts[1].hopper<<" bad="<<m.sim.stats().badParticles<<"\n";
    return complete&&contrasted&&frozen&&restored&&std::abs(partial-.4f)<.001f&&heldBlue==m.room.stock[1]?0:4;
}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR args,int show) try {
    if(std::wstring(args)==L"--reclaim-witness"){try{return reclaimWitness();}catch(const std::exception& e){std::ofstream("reclaim-error.txt")<<e.what();return 3;}}
    if(std::wstring(args)==L"--shake-witness"){try{return shakeWitness();}catch(const std::exception& e){std::ofstream("shake-error.txt")<<e.what();return 3;}}
    if(std::wstring(args)==L"--sieve-witness"){try{return sieveWitness();}catch(const std::exception& e){std::ofstream("sieve-error.txt")<<e.what();return 3;}}
    if(std::wstring(args)==L"--transfer-witness"){try{return transferWitness();}catch(const std::exception& e){std::ofstream("transfer-error.txt")<<e.what();return 3;}}
    if(std::wstring(args)==L"--witness"){try{return witness();}catch(const std::exception& e){std::ofstream("sift-view-error.txt")<<e.what();return 3;}}
    Window v;WNDCLASSW cls{};cls.hInstance=inst;cls.lpfnWndProc=proc;cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"SiftworksMachine";
    if(!RegisterClassW(&cls))return 1;
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"SIFTWORKS - Split Hopper",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,820,nullptr,nullptr,inst,&v);
    if(!wnd)return 2;ShowWindow(wnd,show);SetTimer(wnd,1,16,nullptr);MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return int(msg.wParam);
} catch(const std::exception& e) {MessageBoxA(nullptr,e.what(),"SIFTWORKS startup error",MB_OK|MB_ICONERROR);return 3;}
