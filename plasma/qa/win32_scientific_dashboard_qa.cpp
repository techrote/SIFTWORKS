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
std::string error;
void click(HWND w,const App& a,Action action){
    RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
    auto b=std::find_if(l.btn.begin(),l.btn.end(),[&](const Button& q){return q.action==action;});
    q(b!=l.btn.end(),"ordinary requested action present");
    SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2));
    UpdateWindow(w);
}
std::set<Action> tabCoverage(HWND w,App& a,const char* sizeLabel){
    RECT r{};GetClientRect(w,&r);std::set<Action> all;
    auto dc=CreateCompatibleDC(nullptr);
    auto font=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    auto prev=SelectObject(dc,font);
    const auto original=pictureSnapshot(a.session);unsigned clipped=0;
    for(auto page:{Action::DashboardSpecimens,Action::DashboardProcesses,Action::DashboardField,Action::DashboardDiagnostics,Action::DashboardWorkflow}){
        click(w,a,page);
        q(a.dashboardPage==page&&pictureSnapshot(a.session)==original,"actual scientific navigation is presentation-only");
        const auto l=layout(a,width(r),height(r));
        for(std::size_t i=0;i<l.btn.size();++i){
            const auto& b=l.btn[i];all.insert(b.action);
            RECT overlap{};
            if(b.box.left<0||b.box.right>r.right||b.box.top<0||b.box.bottom>r.bottom)
                throw std::runtime_error(std::string("button outside client: ")+b.label);
            SIZE text{};GetTextExtentPoint32A(dc,b.label,int(std::string_view(b.label).size()),&text);
            if(text.cx>width(b.box)-8){receipt<<"CLIP "<<b.label<<" text="<<text.cx<<" width="<<width(b.box)<<"\n";++clipped;}
            for(std::size_t j=0;j<i;++j)if(IntersectRect(&overlap,&b.box,&l.btn[j].box))
                throw std::runtime_error(std::string("button overlaps: ")+b.label);
        }
        q(l.original.top==262&&l.originalImage.bottom<=l.original.bottom-40,"dashboard cross-sections and captions separate from controls");
    }
    SelectObject(dc,prev);DeleteObject(font);DeleteDC(dc);q(clipped==0,"all tab labels measured to fit");
    receipt<<"All dashboard groups fit and cover "<<all.size()<<" actions at "<<sizeLabel<<" client "<<width(r)<<"x"<<height(r)<<'\n';
    return all;
}
VOID CALLBACK actualTick(HWND,UINT,UINT_PTR,DWORD){
    try{
        if(phase!=0)return;
        auto w=FindWindowW(L"SiftworksPlasmaLab",L"SIFTWORKS Semiconductor Simulation Lab");if(!w)return;
        phase=1;mainWindow=w;activeApp=reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        q(activeApp&&IsWindowVisible(w)&&!activeApp->pictureWorkspace&&activeApp->dashboardPage==Action::DashboardProcesses,"actual normal entrypoint opens organized scientific process panel");
        auto& a=*activeApp;const auto original=pictureSnapshot(a.session);
        RECT r{};GetClientRect(w,&r);
        App legacy;const auto legacyLayout=layout(legacy,width(r),height(r));
        const auto newLayout=layout(a,width(r),height(r));
        q(newLayout.original.top<legacyLayout.original.top&&height(newLayout.originalImage)>height(legacyLayout.originalImage),
          "actual reference raster gets more vertical space than retained legacy layout");
        receipt<<"Legacy image "<<width(legacyLayout.originalImage)<<"x"<<height(legacyLayout.originalImage)
          <<"; dashboard "<<width(newLayout.originalImage)<<"x"<<height(newLayout.originalImage)<<'\n';
        q(ownCapture(w,"dashboard-startup.bmp"),"actual startup capture");
        const auto all=tabCoverage(w,a,"normal");
        for(const auto& b:legacyLayout.btn)q(all.contains(b.action),"every retained legacy control reachable in dashboard groups");
        q(pictureSnapshot(a.session)==original,"all tab navigation exact session bytes unchanged");
        click(w,a,Action::DashboardProcesses);
        click(w,a,Action::RefEtch);
        q(a.session.mode()==selectedMode(Action::RefEtch),"ordinary process selector reaches existing mode");
        click(w,a,Action::ICP);
        q(a.session.mode()==selectedMode(Action::ICP)&&!a.running,"ordinary process selector returns without running simulation");
        const auto selected=pictureSnapshot(a.session);
        click(w,a,Action::DashboardDiagnostics);
        click(w,a,Action::PictureChanges);
        q(a.pictureChanges.enabled()&&pictureSnapshot(a.session)==selected,"ordinary diagnostic display toggle read-only");
        click(w,a,Action::PictureChanges);
        q(!a.pictureChanges.enabled(),"ordinary diagnostic display closes");
        q(ownCapture(w,"dashboard-diagnostics.bmp"),"actual diagnostics tab capture");
        click(w,a,Action::DashboardSpecimens);
        q(ownCapture(w,"dashboard-specimens.bmp"),"actual specimen selector tab capture");
        q(SetWindowPos(w,nullptr,0,0,1160,775,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)!=0,"actual compact window sized");
        const auto compact=tabCoverage(w,a,"compact");
        q(compact==all,"same actions available at compact size");
        click(w,a,Action::DashboardProcesses);
        q(ownCapture(w,"dashboard-compact.bmp"),"actual compact process capture");
        SendMessageW(w,WM_KEYDOWN,VK_F2,0);
        q(a.pictureWorkspace&&pictureSnapshot(a.session)==selected,"F2 inspection preserves session");
        SendMessageW(w,WM_KEYDOWN,VK_F2,0);
        q(!a.pictureWorkspace&&a.dashboardPage==Action::DashboardProcesses&&pictureSnapshot(a.session)==selected,"F2 restores same dashboard tab and exact session");
        {std::ofstream f("dashboard-private.siftplasma");a.session.save(f);q(bool(f),"existing snapshot saved in private fixture");}
        bool legacyDocument=false;std::ifstream f("dashboard-private.siftplasma");
        q(pictureSnapshot(Session::load(f,legacyDocument))==selected&&!legacyDocument,"existing snapshot reopens byte exactly");
        phase=2;PostMessageW(w,WM_CLOSE,0,0);
    }catch(const std::exception& ex){error=ex.what();phase=99;if(mainWindow)PostMessageW(mainWindow,WM_CLOSE,0,0);}
}
}
int main(){
    receipt.open("scientific-dashboard-native-qa.txt");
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
        receipt<<"PASS "<<checks<<" professional dashboard checks\n";return 0;
    }catch(const std::exception& ex){receipt<<"STOP "<<ex.what()<<" / "<<error<<'\n';return 1;}
}
