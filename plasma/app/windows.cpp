// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <windowsx.h>
#include "model/lab.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace sift::plasma;
constexpr COLORREF bg=RGB(17,22,29), panel=RGB(32,40,50), edge=RGB(60,75,88), ink=RGB(231,240,246),
 muted=RGB(151,177,191), accent=RGB(51,179,178), active=RGB(37,118,123);
enum class Action { Run, Step, Reset, Save, Open, Etch, Deposit };
struct App {
    Lab lab;
    bool running=false;
    int dragging=-1, mouseX=-1,mouseY=-1;
    std::string message="Ready. Change controls, Run or Step; compare calculated material sections.";
    void knob(int n,unsigned value){
        auto c=lab.controls();
        if(n==0)c.source=value; else if(n==1)c.bias=value; else c.spread=value;
        lab.setControls(c);
    }
    void advance(){
        auto stock=lab.controls().operation==Operation::Etch?lab.etchRemaining():lab.filmRemaining();
        if(!stock){running=false;message="Selected source exhausted; switch source or reset.";return;}
        try{auto d=lab.step();message="Last step: "+std::to_string(d.emitted)+" source; "+std::to_string(d.etched+d.deposited)+" actual changes.";
            if(!d.emitted&&lab.controls().source==0){running=false;message="Source is zero. No geometry or inventory changes.";}
        }catch(const std::exception& e){message=e.what();running=false;}
    }
    void apply(Action a){
        switch(a){
        case Action::Run:running=!running;message=running?"Running normalized steps.":"Paused.";break;
        case Action::Step:running=false;advance();break;
        case Action::Reset:running=false;lab.reset();message="Reference restored; source stock and history reset.";break;
        case Action::Etch: case Action::Deposit:{
            auto c=lab.controls();c.operation=a==Action::Etch?Operation::Etch:Operation::Deposit;
            lab.setControls(c);message="Operation changed; specimen and both inventories retained.";break;}
        default:break;
        }
    }
};
struct Button { RECT box; Action action; const char* label; };
struct Layout {
    std::vector<Button> btn;
    RECT bars[3], original{}, current{}, originalImage{}, currentImage{}, readouts{};
};
RECT box(int x,int y,int w,int h){return {x,y,x+w,y+h};}
int width(RECT r){return r.right-r.left;}int height(RECT r){return r.bottom-r.top;}
bool contains(RECT r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
RECT fit(RECT card,const Section& s){
    const int availW=std::max(1,width(card)-24),availH=std::max(1,height(card)-62);
    const int scale=std::max(1,std::min(availW/s.width,availH/s.height));
    const int w=s.width*scale,h=s.height*scale;
    return box(card.left+(width(card)-w)/2,card.top+37+(availH-h)/2,w,h);
}
Layout layout(const App& a,int w,int h){
    Layout l;int x=20;
    auto add=[&](int n,Action action,const char* label){l.btn.push_back({box(x,75,n,34),action,label});x+=n+7;};
    add(99,Action::Run,a.running?"Pause [Space]":"Run [Space]");add(74,Action::Step,"Step [N]");
    add(83,Action::Reset,"Reset [R]");add(72,Action::Save,"Save");add(72,Action::Open,"Open");
    add(85,Action::Etch,"Etch"); add(91,Action::Deposit,"Deposit");
    const int col=(w-60)/3;
    for(int i=0;i<3;i++)l.bars[i]=box(22+i*(col+10),143,col-4,16);
    const int paneW=(w-52)/2,paneH=std::max(150,h-190-148);
    l.original=box(20,187,paneW,paneH);l.current=box(32+paneW,187,paneW,paneH);
    l.originalImage=fit(l.original,a.lab.reference());l.currentImage=fit(l.current,a.lab.section());
    l.readouts=box(20,l.current.bottom+10,w-40,124);
    return l;
}
void fill(HDC dc,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
void lineText(HDC dc,RECT r,const std::string& text,COLORREF c){
    SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
    DrawTextA(dc,text.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
}
void bordered(HDC dc,RECT r,COLORREF c){fill(dc,r,edge);++r.left;++r.top;--r.right;--r.bottom;fill(dc,r,c);}
const char* matName(Material m){
    static const char* names[]={"Empty","InP","Protected mask","Film","SiC","GaN","AlGaN","Si"};
    return names[static_cast<unsigned>(m)];
}
COLORREF matColor(Material m){
    static constexpr COLORREF colors[]={RGB(12,16,24),RGB(40,131,142),RGB(212,172,84),RGB(179,130,222),
        RGB(100,145,154),RGB(46,154,105),RGB(50,122,103),RGB(118,124,152)};
    return colors[static_cast<unsigned>(m)];
}
void pixels(HDC dc,RECT r,const Section& s){
    std::vector<std::uint32_t> image(s.cells.size());
    for(std::size_t i=0;i<s.cells.size();i++){
        auto c=matColor(s.cells[i]);image[i]=(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
    }
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=s.width;bi.bmiHeader.biHeight=-s.height;bi.bmiHeader.biPlanes=1;
    bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,r.left,r.top,width(r),height(r),0,0,s.width,s.height,image.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
}
void render(HDC dc,const App& a,int w,int h){
    auto l=layout(a,w,h);fill(dc,box(0,0,w,h),bg);
    HFONT normal=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    HFONT heading=CreateFontA(-24,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    auto old=SelectObject(dc,heading);
    lineText(dc,box(20,11,w-40,31),"SIFTWORKS  /  PLASMA LAB",ink);
    SelectObject(dc,normal);
    lineText(dc,box(20,43,w-40,22),"Qualitative numerical model  |  normalized units, NOT real equipment settings  |  "+a.lab.reference().specimen,muted);
    auto c=a.lab.controls();
    for(auto b:l.btn){
        bool on=(b.action==Action::Run&&a.running)||(b.action==Action::Etch&&c.operation==Operation::Etch)||
            (b.action==Action::Deposit&&c.operation==Operation::Deposit);
        bordered(dc,b.box,on?active:panel);RECT r=b.box;r.left+=8;lineText(dc,r,b.label,ink);
    }
    const unsigned val[]={c.source,c.bias,c.spread};const char* names[]={"Source  (packets)","Bias proxy  (direct share/yield)","Angular spread"};
    for(int i=0;i<3;i++){
        const auto b=l.bars[i];lineText(dc,box(b.left,b.top-24,width(b),22),std::string(names[i])+"  "+std::to_string(val[i])+"%",ink);
        bordered(dc,b,bg);if(val[i])fill(dc,box(b.left+2,b.top+2,(width(b)-4)*static_cast<int>(val[i])/100,height(b)-4),accent);
    }
    lineText(dc,box(20,163,w-40,20),"Click/drag a bar to vary the next computed step. Escape pauses; closing the window exits.",muted);
    bordered(dc,l.original,panel);bordered(dc,l.current,panel);
    lineText(dc,box(l.original.left+12,l.original.top+6,width(l.original)-24,24),"REFERENCE  /  original occupancy",ink);
    lineText(dc,box(l.current.left+12,l.current.top+6,width(l.current)-24,24),"LIVE  /  step "+std::to_string(a.lab.tick()),ink);
    pixels(dc,l.originalImage,a.lab.reference());pixels(dc,l.currentImage,a.lab.section());
    int lx=l.current.left+12, ly=l.current.bottom-20;
    for(auto m:{Material::Empty,Material::InP,Material::Mask,Material::Film}){
        fill(dc,box(lx,ly+3,11,11),matColor(m));lineText(dc,box(lx+15,ly,110,18),matName(m),muted);lx+=m==Material::Mask?128:72;
    }
    auto r=l.readouts;bordered(dc,r,panel);
    auto ld=a.lab.ledger();auto d=a.lab.diagnostics();
    lineText(dc,box(r.left+12,r.top+4,width(r)-24,24),
      "Stock left  |  etch "+std::to_string(a.lab.etchRemaining())+"    film "+std::to_string(a.lab.filmRemaining())+
      "    |  ledger "+(a.lab.balanced()?std::string("BALANCED"):std::string("ERROR")),ink);
    lineText(dc,box(r.left+12,r.top+30,width(r)-24,21),
      "Accepted cells  |  removed "+std::to_string(ld.acceptedEtch)+"    deposited "+std::to_string(ld.acceptedFilm)+
      "    |  escaped "+std::to_string(ld.escaped)+"    blocked "+std::to_string(ld.blocked)+"    rejected "+std::to_string(ld.rejected),ink);
    lineText(dc,box(r.left+12,r.top+52,width(r)-24,21),
      "Actual top profile  |  max recess "+std::to_string(d.maxNetRecess)+"    max growth "+std::to_string(d.maxNetGrowth)+
      "    exposed columns "+std::to_string(d.exposedColumns)+"    (grid cells, not nm)",muted);
    std::string info=a.message;
    for(int j=0;j<2;j++){
        const auto im=j?l.currentImage:l.originalImage;
        const auto& sec=j?a.lab.section():a.lab.reference();
        if(contains(im,a.mouseX,a.mouseY)){
            int xx=(a.mouseX-im.left)*sec.width/width(im), yy=(a.mouseY-im.top)*sec.height/height(im);
            info=std::string(j?"Live":"Reference")+" cell ("+std::to_string(xx)+","+std::to_string(yy)+"): "+matName(sec.at(xx,yy));
        }
    }
    lineText(dc,box(r.left+12,r.top+80,width(r)-24,22),info,accent);
    SelectObject(dc,old);DeleteObject(normal);DeleteObject(heading);
}
void fileAction(HWND wnd,App& a,bool save){
    a.running=false; wchar_t path[MAX_PATH]=L"";
    OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=wnd;d.lpstrFilter=L"Plasma specimen (*.siftplasma)\0*.siftplasma\0All files\0*.*\0";
    d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrDefExt=L"siftplasma";d.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&d):GetOpenFileNameW(&d)))return;
    try{
        const std::filesystem::path p(path);
        if(save){std::ofstream f(p);a.lab.save(f);f.close();if(!f)throw std::runtime_error("snapshot write failed");}
        else{std::ifstream f(p);auto next=Lab::load(f);a.lab=std::move(next);}
        a.message=save?"Snapshot saved, including original, live geometry, stock and history.":"Snapshot restored.";
    }catch(const std::exception& e){a.message=e.what();MessageBoxA(wnd,e.what(),"Snapshot failed",MB_OK|MB_ICONERROR);}
}
void updateBar(HWND wnd,App& a,int x){
    RECT client{};GetClientRect(wnd,&client);auto l=layout(a,width(client),height(client));
    const auto b=l.bars[a.dragging];a.knob(a.dragging,static_cast<unsigned>(std::clamp((x-static_cast<int>(b.left))*100/std::max(1,width(b)-1),0,100)));
}
LRESULT CALLBACK proc(HWND wnd,UINT msg,WPARAM w,LPARAM p){
    auto* a=reinterpret_cast<App*>(GetWindowLongPtrW(wnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE){
        auto* cs=reinterpret_cast<CREATESTRUCTW*>(p);a=static_cast<App*>(cs->lpCreateParams);SetWindowLongPtrW(wnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));
    }
    if(!a)return DefWindowProcW(wnd,msg,w,p);
    switch(msg){
    case WM_CREATE:SetTimer(wnd,1,100,nullptr);return 0;
    case WM_GETMINMAXINFO:{auto* mm=reinterpret_cast<MINMAXINFO*>(p);mm->ptMinTrackSize={820,620};return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(wnd,&ps);RECT r{};GetClientRect(wnd,&r);const int ww=width(r),hh=height(r);
        if(ww>0&&hh>0){HDC mem=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,ww,hh);auto old=SelectObject(mem,bitmap);
          render(mem,*a,ww,hh);BitBlt(dc,0,0,ww,hh,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bitmap);DeleteDC(mem);}
        EndPaint(wnd,&ps);return 0;}
    case WM_TIMER:if(a->running){a->advance();InvalidateRect(wnd,nullptr,FALSE);}return 0;
    case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE){a->running=false;InvalidateRect(wnd,nullptr,FALSE);}return 0;
    case WM_KEYDOWN:
        if(p&(1LL<<30))return 0;
        if(w==VK_SPACE)a->apply(Action::Run);else if(w=='N')a->apply(Action::Step);else if(w=='R')a->apply(Action::Reset);
        else if(w==VK_ESCAPE){a->running=false;a->message="Paused.";}else return DefWindowProcW(wnd,msg,w,p);
        InvalidateRect(wnd,nullptr,FALSE);return 0;
    case WM_LBUTTONDOWN:{
        int x=GET_X_LPARAM(p),y=GET_Y_LPARAM(p);RECT r{};GetClientRect(wnd,&r);auto l=layout(*a,width(r),height(r));
        for(auto b:l.btn)if(contains(b.box,x,y)){if(b.action==Action::Save||b.action==Action::Open)fileAction(wnd,*a,b.action==Action::Save);else a->apply(b.action);break;}
        for(int i=0;i<3;i++)if(contains(l.bars[i],x,y)){a->dragging=i;SetCapture(wnd);updateBar(wnd,*a,x);break;}
        InvalidateRect(wnd,nullptr,FALSE);return 0;}
    case WM_MOUSEMOVE:a->mouseX=GET_X_LPARAM(p);a->mouseY=GET_Y_LPARAM(p);
        if(a->dragging>=0)updateBar(wnd,*a,a->mouseX);InvalidateRect(wnd,nullptr,FALSE);return 0;
    case WM_LBUTTONUP:if(a->dragging>=0){a->dragging=-1;ReleaseCapture();}return 0;
    case WM_CAPTURECHANGED:a->dragging=-1;return 0;
    case WM_DESTROY:KillTimer(wnd,1);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(wnd,msg,w,p);
}
bool capture(const App& a,const char* path){
    const int w=1200,h=760;BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dc||!bmp||!bits){if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);return false;}
    auto old=SelectObject(dc,bmp);render(dc,a,w,h);GdiFlush();
    BITMAPFILEHEADER head{};head.bfType=0x4d42;head.bfOffBits=sizeof(head)+sizeof(BITMAPINFOHEADER);head.bfSize=head.bfOffBits+w*h*4;
    std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&head),sizeof(head));
    f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(reinterpret_cast<const char*>(bits),w*h*4);
    f.close();SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);return bool(f);
}
int witness(){
    App a;std::ofstream report("plasma-native-witness.txt");if(!report)return 1;
    if(!capture(a,"plasma-start.bmp"))return 2;
    a.knob(0,100);a.knob(1,90);a.knob(2,0);a.apply(Action::Run);
    for(int i=0;i<50;i++)if(a.running)a.advance();
    a.apply(Action::Run);
    if(a.running||!a.lab.balanced()||a.lab.ledger().acceptedEtch==0||a.lab.section()==a.lab.reference())return 3;
    if(!capture(a,"plasma-etched.bmp"))return 4;
    a.apply(Action::Deposit);a.apply(Action::Step);
    for(int i=0;i<10;i++)a.apply(Action::Step);
    if(a.running||!a.lab.balanced()||a.lab.ledger().acceptedFilm==0)return 5;
    if(!capture(a,"plasma-film.bmp"))return 6;
    std::ostringstream state;a.lab.save(state);std::istringstream in(state.str());auto loaded=Lab::load(in);
    std::ostringstream result;loaded.save(result);if(result.str()!=state.str())return 7;
    report<<"Native GDI offscreen renderer and shared action handlers; no foreground input.\n"
     <<"steps="<<a.lab.tick()<<" removed="<<a.lab.ledger().acceptedEtch<<" deposited="<<a.lab.ledger().acceptedFilm
     <<" remaining_etch="<<a.lab.etchRemaining()<<" remaining_film="<<a.lab.filmRemaining()<<" balanced="<<a.lab.balanced()<<"\n";
    a.apply(Action::Reset);if(a.lab.section()!=a.lab.reference()||a.lab.tick()!=0)return 8;
    report<<"reset, source/operation knobs, run/pause/step, exact snapshot roundtrip passed\n";return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR command,int show){
    if(std::wstring(command).find(L"--witness")!=std::wstring::npos)return witness();
    SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"SiftworksPlasmaLab";
    if(!RegisterClassW(&wc))return 1;
    HWND wnd=CreateWindowW(wc.lpszClassName,L"SIFTWORKS Plasma Lab",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1160,760,nullptr,nullptr,instance,&a);
    if(!wnd)return 2;ShowWindow(wnd,show);UpdateWindow(wnd);
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return static_cast<int>(msg.wParam);
}
