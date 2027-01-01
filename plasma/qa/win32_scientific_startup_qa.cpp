// Standalone own-app QA. No global input hooks, owner desktop access or desktop switching.
#define wWinMain stockWWinMain
#include "../app/windows.cpp"
#undef wWinMain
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
std::string original,error;
VOID CALLBACK actualStartupTick(HWND,UINT,UINT_PTR,DWORD){
    try{
        if(phase==0){
            HWND w=FindWindowW(L"SiftworksPlasmaLab",L"SIFTWORKS Semiconductor Simulation Lab");
            if(!w)return;
            mainWindow=w;activeApp=reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
            q(activeApp&&IsWindowVisible(w),"actual normal executable entrypoint created application window");
            q(!activeApp->pictureWorkspace&&!activeApp->running,"normal startup is scientific simulator, not picture workspace");
            original=pictureSnapshot(activeApp->session);
            RECT r{};GetClientRect(w,&r);
            const auto l=layout(*activeApp,width(r),height(r));
            q(activeApp->dashboardPage==Action::DashboardProcesses&&l.btn.size()>20&&width(l.chamber)>0&&height(l.chamberClip)>0,"existing full simulator controls and diagnostics visible");
            for(auto mode:{Action::ICP,Action::RIE,Action::PE,Action::DRIE,Action::PECVD,Action::ICPCVD,Action::ALD,Action::NanoCVD,Action::IBE,Action::IBD,Action::PolishSel}){
                q(std::any_of(l.btn.begin(),l.btn.end(),[&](const Button& b){return b.action==mode;}),"existing scientific mode selector retained");
            }
            q(std::any_of(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::BeginnerGuide&&std::string(b.label)=="Model guide [F1]";}),"professional model guide visible");
            q(ownCapture(w,"scientific-startup.bmp"),"actual normal scientific startup GDI capture");
            phase=1;SendMessageW(w,WM_KEYDOWN,VK_F1,0);
            q(phase==2&&pictureSnapshot(activeApp->session)==original,"normal scientific F1 guide leaves exact session data");
            SendMessageW(w,WM_KEYDOWN,VK_F2,0);
            q(activeApp->pictureWorkspace&&pictureSnapshot(activeApp->session)==original,"optional cross-section inspection does not reset");
            q(ownCapture(w,"scientific-sections.bmp"),"actual cross-section inspection GDI capture");
            SendMessageW(w,WM_KEYDOWN,VK_F2,0);
            q(!activeApp->pictureWorkspace&&pictureSnapshot(activeApp->session)==original,"F2 restores scientific simulator with exact session");
            {std::ofstream f("scientific-private.siftplasma");activeApp->session.save(f);q(bool(f),"existing canonical serializer wrote isolated snapshot");}
            bool legacy=false;std::ifstream f("scientific-private.siftplasma");
            q(pictureSnapshot(Session::load(f,legacy))==original&&!legacy,"existing snapshot reopens byte exactly");
            phase=3;PostMessageW(w,WM_CLOSE,0,0);
        }else if(phase==1){
            HWND guide=FindWindowW(nullptr,L"");
            // Enumerate only this own thread's modal windows.
            struct Match{HWND win=nullptr;};Match m;
            EnumThreadWindows(GetCurrentThreadId(),[](HWND d,LPARAM l)->BOOL{
                auto* m=reinterpret_cast<Match*>(l);if(IsWindowVisible(d)&&name(d)=="SIFTWORKS - scientific model guide"){m->win=d;return FALSE;}return TRUE;
            },reinterpret_cast<LPARAM>(&m));
            if(!m.win)return;
            guide=m.win;
            q(name(GetDlgItem(guide,510))=="MODEL SCOPE"&&name(GetDlgItem(guide,514))=="INTERPRETING DIAGNOSTICS","scientific guide contains model limits and diagnostics, no art activity");
            q(!GetDlgItem(guide,420)&&!GetDlgItem(guide,417),"no Lantern/picture-action buttons in normal guide");
            RECT cr{};GetClientRect(guide,&cr);
            for(auto id:{510,511,512,513,514,515,516,517,IDCANCEL}){
                RECT rr{};auto h=GetDlgItem(guide,id);q(h&&GetWindowRect(h,&rr),"guide actual control exists");
                POINT a{rr.left,rr.top},b{rr.right,rr.bottom};ScreenToClient(guide,&a);ScreenToClient(guide,&b);
                q(a.x>=0&&a.y>=0&&b.x<=cr.right&&b.y<=cr.bottom,"guide control fits client");
            }
            q(ownCapture(guide,"scientific-guide.bmp"),"actual model guide GDI capture");
            phase=2;PostMessageW(guide,WM_COMMAND,IDCANCEL,0);
        }
    }catch(const std::exception& ex){
        error=ex.what();phase=99;
        EnumThreadWindows(GetCurrentThreadId(),[](HWND w,LPARAM)->BOOL{if(w!=mainWindow)PostMessageW(w,WM_CLOSE,0,0);return TRUE;},0);
        if(mainWindow)PostMessageW(mainWindow,WM_CLOSE,0,0);
    }
}
}
int main(){
    receipt.open("scientific-workspace-native-qa.txt");
    try{
        HDESK desk=CreateDesktopW((L"SiftScientificQA-"+std::to_wstring(GetCurrentProcessId())).c_str(),nullptr,nullptr,0,
          DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk&&SetThreadDesktop(desk),"private own test desktop");
        auto input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto in=desktopName(input),own=desktopName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!in.empty()&&!own.empty()&&in!=own,"not owner input desktop");
        auto timer=SetTimer(nullptr,0,20,actualStartupTick);q(timer!=0,"own-thread startup observation timer");
        wchar_t command[]=L"";
        const int result=stockWWinMain(GetModuleHandleW(nullptr),nullptr,command,SW_SHOWNOACTIVATE);
        KillTimer(nullptr,timer);
        q(error.empty()&&phase==3&&result==0,"actual normal entrypoint exited successfully");
        receipt<<"PASS "<<checks<<" scientific startup checks\n";return 0;
    }catch(const std::exception& ex){receipt<<"STOP "<<ex.what()<<" / "<<error<<'\n';return 1;}
}
