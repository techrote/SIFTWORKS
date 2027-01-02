// Standalone own-app QA. No global input hooks, owner desktop access or desktop switching.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <vector>
#include <utility>
static std::vector<std::pair<std::string,int>> drawn;
static int WINAPI witnessDrawTextA(HDC dc,LPCSTR txt,int n,LPRECT rect,UINT flags){
    std::string t(txt,n<0?strlen(txt):size_t(n));SIZE z{};int fit=0;
    GetTextExtentExPointA(dc,t.c_str(),int(t.size()),rect->right-rect->left,&fit,nullptr,&z);
    drawn.emplace_back(t,fit);
    return ::DrawTextA(dc,txt,n,rect,flags);
}
#define DrawTextA witnessDrawTextA
#define wWinMain stockWWinMain
#include "../app/windows.cpp"
#undef wWinMain
#undef DrawTextA
#include <set>
namespace {
std::ofstream receipt;
unsigned checks=0;
void q(bool ok,const char* msg){++checks;receipt<<(ok?"PASS ":"FAIL ")<<msg<<'\n';if(!ok)throw std::runtime_error(msg);}
std::string name(HWND w){int n=GetWindowTextLengthA(w);std::string s(std::size_t(n)+1,'\0');GetWindowTextA(w,s.data(),n+1);s.resize(n);return s;}
std::wstring desktopName(HDESK d){wchar_t b[128]{};DWORD n=0;if(d)GetUserObjectInformationW(d,UOI_NAME,b,sizeof(b),&n);return b;}
bool ownCapture(HWND wnd,const char* path){
    RECT r{};if(!GetWindowRect(wnd,&r))return false;const int w=width(r),h=height(r);
    if(w<=0||h<=0||w>1600||h>1400)return false;
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;
    auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dc||!bmp||!bits){if(dc)DeleteDC(dc);if(bmp)DeleteObject(bmp);return false;}
    auto old=SelectObject(dc,bmp);PatBlt(dc,0,0,w,h,BLACKNESS);
    bool ok=PrintWindow(wnd,dc,0)!=0;GdiFlush();
    std::set<std::uint32_t> colors;auto pixels=static_cast<std::uint32_t*>(bits);
    for(int i=0;i<w*h;i++)colors.insert(pixels[i]&0xffffff);
    ok=ok&&colors.size()>8;
    if(ok){
        BITMAPFILEHEADER head{};head.bfType=0x4d42;head.bfOffBits=sizeof(head)+sizeof(BITMAPINFOHEADER);head.bfSize=head.bfOffBits+w*h*4;
        std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&head),sizeof(head));f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(reinterpret_cast<const char*>(bits),w*h*4);f.close();ok=bool(f);
    }
    receipt<<"Capture "<<path<<" "<<w<<"x"<<h<<" colours "<<colors.size()<<" "<<(ok?"PASS":"unavailable")<<'\n';
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);return ok;
}


int phase=0;
HWND mainWindow=nullptr;
App* activeApp=nullptr;
std::string error;
void click(HWND w,const App& a,Action action){
    RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
    auto b=std::find_if(l.btn.begin(),l.btn.end(),[&](const Button& q){return q.action==action;});
    q(b!=l.btn.end(),"ordinary requested action present");
    SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2));
    UpdateWindow(w);
}
VOID CALLBACK actualTick(HWND,UINT,UINT_PTR,DWORD){
    try{
        if(phase!=0)return;
        auto w=FindWindowW(L"SiftworksPlasmaLab",L"SIFTWORKS Semiconductor Simulation Lab");if(!w)return;
        phase=1;mainWindow=w;activeApp=reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        q(activeApp&&IsWindowVisible(w)&&!activeApp->pictureWorkspace&&activeApp->dashboardPage==Action::DashboardProcesses,"actual normal entrypoint opens organized scientific process panel");

        auto& a=*activeApp;
        bool legacy=false; std::ifstream fixture("retained-checkpoint.sift");
        a.session=Session::load(fixture,legacy);
        q(!legacy&&a.session.afterEtch(),"retained exact checkpoint fixture loaded directly");
        const auto& original=a.session.lab().reference();
        const auto& frozen=a.session.afterEtch()->section();
        const auto& live=a.session.lab().section();
        q(original.cells!=frozen.cells,"actual original and frozen checkpoint distinct");
        q(frozen.cells!=live.cells,"actual live and frozen checkpoint distinct"); const auto bytes=pictureSnapshot(a.session);
        click(w,a,Action::DashboardDiagnostics);
        click(w,a,Action::PictureChanges);
        q(a.pictureChanges.enabled(),"ordinary diagnostic toggle");
        auto paint=[&](const char* path){
            drawn.clear(); InvalidateRect(w,nullptr,FALSE); UpdateWindow(w);
            q(ownCapture(w,path),"own-window actual GDI capture");
        };
        auto has=[&](std::string_view prefix){return std::any_of(drawn.begin(),drawn.end(),[&](const auto& t){return t.first.rfind(prefix,0)==0&&t.second>=int(prefix.size());});};
        auto containsText=[&](std::string_view needle){return std::any_of(drawn.begin(),drawn.end(),[&](const auto& t){return t.first.find(needle)!=std::string::npos;});};
        RECT r{}; GetClientRect(w,&r); auto l=layout(a,width(r),height(r));
        SendMessageW(w,WM_MOUSEMOVE,0,MAKELPARAM(1,1));
        paint("frozen-overview.bmp");
        q(containsText("AFTER ETCH / frozen step"),"frozen left title");
        q(containsText("changes vs original"),"current overlay explicitly original-relative");
        q(has("Cumulative trial ledger (from original)"),"cumulative ledger label visible");
        q(has("Original -> live | Committed"),"summary original baseline visible");
        SendMessageW(w,WM_MOUSEMOVE,0,MAKELPARAM(l.currentImage.left+width(l.currentImage)/2,l.currentImage.top+height(l.currentImage)/2));
        paint("frozen-hover-live.bmp");
        q(has("Original -> live"),"live hover retains original baseline");
        SendMessageW(w,WM_MOUSEMOVE,0,MAKELPARAM(l.originalImage.left+width(l.originalImage)/2,l.originalImage.top+height(l.originalImage)/2));
        paint("frozen-hover-left.bmp");
        q(has("Frozen after etch cell"),"left hover correctly identifies frozen checkpoint");
        click(w,a,Action::Compare);
        SendMessageW(w,WM_MOUSEMOVE,0,MAKELPARAM(1,1));
        paint("original-overview.bmp");
        q(has("REFERENCE / original occupancy"),"ordinary compare toggles original left");
        q(containsText("changes vs original"),"overlay basis unchanged after switching");
        q(has("Original -> live | Committed"),"summary remains original-relative");
        q(pictureSnapshot(a.session)==bytes,"display and hover leave canonical snapshot exact");
        phase=2;PostMessageW(w,WM_CLOSE,0,0);
    }catch(const std::exception& ex){error=ex.what();phase=99;if(mainWindow)PostMessageW(mainWindow,WM_CLOSE,0,0);}
}
}
int main(){
    receipt.open("comparison-basis-native-qa.txt");
    try{
        HDESK desk=CreateDesktopW((L"SiftDashboardQA-"+std::to_wstring(GetCurrentProcessId())).c_str(),nullptr,nullptr,0,
          DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk&&SetThreadDesktop(desk),"private own test desktop");
        auto input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto in=desktopName(input),own=desktopName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!in.empty()&&!own.empty()&&in!=own,"not owner input desktop");
        auto timer=SetTimer(nullptr,0,20,actualTick);q(timer!=0,"own-thread startup observer");
        wchar_t command[]=L"";
        const int result=stockWWinMain(GetModuleHandleW(nullptr),nullptr,command,SW_SHOWNOACTIVATE);
        KillTimer(nullptr,timer);
        q(error.empty()&&phase==2&&result==0,"actual normal entrypoint completed");
        receipt<<"PASS "<<checks<<" comparison basis checks\n";return 0;
    }catch(const std::exception& ex){receipt<<"STOP "<<ex.what()<<" / "<<error<<'\n';return 1;}
}
