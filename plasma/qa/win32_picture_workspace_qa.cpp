// SPDX-License-Identifier: GPL-3.0-only
// Own-app UI witness only. A private unswitched desktop is required.
#define wWinMain originalWWinMain
#include "../app/windows.cpp"
#undef wWinMain
#include <set>

namespace {
std::ofstream receipt;
unsigned checks=0;
void q(bool ok,const char* what){++checks;receipt<<(ok?"PASS ":"FAIL ")<<what<<'\n';if(!ok)throw std::runtime_error(what);}
std::wstring deskName(HDESK d){wchar_t n[128]{};DWORD got=0;if(d)GetUserObjectInformationW(d,UOI_NAME,n,sizeof(n),&got);return n;}
std::string title(HWND w){int n=GetWindowTextLengthA(w);std::string s(std::size_t(n)+1,'\0');GetWindowTextA(w,s.data(),n+1);s.resize(n);return s;}
void click(HWND w,const App& a,Action action){
    RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
    auto b=std::find_if(l.btn.begin(),l.btn.end(),[&](const Button& x){return x.action==action;});
    q(b!=l.btn.end(),"ordinary action present");
    SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2));
}
void captureShell(HWND w,const App& a,const char* path){
    RECT wr{},cr{};GetWindowRect(w,&wr);GetClientRect(w,&cr);const int ww=width(wr),hh=height(wr);
    POINT origin{0,0};ClientToScreen(w,&origin);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=ww;bi.bmiHeader.biHeight=-hh;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    q(dc&&bmp&&bits,"native offscreen GDI capture allocated");
    auto old=SelectObject(dc,bmp);PatBlt(dc,0,0,ww,hh,BLACKNESS);
    q(PrintWindow(w,dc,0)!=0,"actual own-window PrintWindow captured");GdiFlush();
    const auto l=layout(a,width(cr),height(cr));
    auto sample=[&](const Section& p,RECT r){
        unsigned matched=0;auto* data=static_cast<std::uint32_t*>(bits);
        const int x0=origin.x-wr.left+r.left,y0=origin.y-wr.top+r.top;
        for(int y=0;y<p.height;++y)for(int x=0;x<p.width;++x){
            const int sx=x0+(2*x+1)*width(r)/(2*p.width),sy=y0+(2*y+1)*height(r)/(2*p.height);
            const auto c=matColor(p.at(x,y));const std::uint32_t rgb=(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
            if(sx>=0&&sx<ww&&sy>=0&&sy<hh&&(data[std::size_t(sy)*ww+sx]&0xffffff)==rgb)++matched;
        }
        receipt<<"Picture "<<width(r)<<"x"<<height(r)<<" matched "<<matched<<"/"<<p.cells.size()<<'\n';
        q(matched==p.cells.size(),"actual shell picture exact palette cell centres");
    };
    sample(a.session.lab().reference(),l.originalImage);sample(a.session.lab().section(),l.currentImage);
    BITMAPFILEHEADER bf{};bf.bfType=0x4d42;bf.bfOffBits=sizeof(bf)+sizeof(BITMAPINFOHEADER);bf.bfSize=bf.bfOffBits+ww*hh*4;
    std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&bf),sizeof(bf));f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(bi.bmiHeader));f.write(reinterpret_cast<const char*>(bits),ww*hh*4);f.close();
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);q(bool(f),"actual shell capture saved");
}
void shellGeometry(HWND w,const App& a){
    RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
    q(a.pictureWorkspace&&l.btn.size()==6,"beginner exposes exactly six ordinary actions");
    HDC dc=CreateCompatibleDC(nullptr);auto font=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    auto old=SelectObject(dc,font);
    for(std::size_t i=0;i<l.btn.size();++i){
        const auto& b=l.btn[i];SIZE text{};GetTextExtentPoint32A(dc,b.label,int(std::string_view(b.label).size()),&text);
        q(b.box.left>=0&&b.box.top>=0&&b.box.right<=r.right&&b.box.bottom<=r.bottom&&text.cx<=width(b.box)-10,"actual button and label fit");
        for(std::size_t j=0;j<i;++j){RECT overlap{};q(!IntersectRect(&overlap,&b.box,&l.btn[j].box),"simple buttons do not overlap");}
    }
    SelectObject(dc,old);DeleteObject(font);DeleteDC(dc);
    q(l.originalImage.left>=l.original.left&&l.originalImage.right<=l.original.right&&l.currentImage.left>=l.current.left&&l.currentImage.right<=l.current.right,"both main images inside cards");
    q(l.originalImage.bottom<=l.original.bottom-40&&l.currentImage.bottom<=l.current.bottom-40,"image does not obscure card captions");
}
struct Edit { App* app; HWND owner,editor=nullptr; std::string before,error; int phase=0; std::vector<Material> expected; };
Edit* edit=nullptr;
BOOL CALLBACK ownDialog(HWND d,LPARAM){
    if(!edit||!IsWindowVisible(d))return TRUE;
    auto& e=*edit;
    try{
        if(title(d)=="Fresh fictional colour picture"&&GetWindow(d,GW_OWNER)==e.owner&&e.phase==0){
            e.editor=d;auto* p=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(d,DWLP_USER));q(p&&p->preview,"main Edit opens actual drawing dialog");
            const auto source=p->preview->picture;const auto c=static_cast<Material>((unsigned(source.at(0,0))+1)%material_count);
            e.expected=source.cells;
            for(int y=0;y<3;y++)for(int x=0;x<5;x++)e.expected[std::size_t(y)*source.width+x]=c;
            const std::string fields[]={"rect","0","0","5","3",std::to_string(unsigned(c)),"any","single"};
            for(int i=0;i<8;i++)SetWindowTextA(GetDlgItem(d,300+i),fields[i].c_str());
            SendMessageW(d,WM_COMMAND,330,0);
            q(p->preview->picture.cells==e.expected&&pictureSnapshot(e.app->session)==e.before,"direct edit produces exact private draft, no live mutation");
            e.phase=1;PostMessageW(d,WM_COMMAND,IDOK,0);
        }else if(title(d)=="Confirm fresh fictional drawing"&&GetWindow(d,GW_OWNER)==e.editor&&e.phase==1){
            q(pictureSnapshot(e.app->session)==e.before,"actual accept confirmation not yet committed");
            e.phase=2;PostMessageW(d,WM_COMMAND,IDOK,0);
        }
    }catch(const std::exception& ex){e.error=ex.what();e.phase=99;PostMessageW(d,WM_COMMAND,IDCANCEL,0);if(e.editor&&e.editor!=d)PostMessageW(e.editor,WM_COMMAND,IDCANCEL,0);}
    return TRUE;
}
VOID CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),ownDialog,0);}
}
int main(){
    receipt.open("picture-workspace-native-qa.txt");
    try{
        HDESK desk=CreateDesktopW((L"SiftPictureShellQA-"+std::to_wstring(GetCurrentProcessId())).c_str(),nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk&&SetThreadDesktop(desk)!=0,"own private desktop created and bound");
        HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto in=deskName(input),own=deskName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!in.empty()&&!own.empty()&&in!=own,"own desktop differs from input desktop");
        SetProcessDPIAware();App a;a.pictureWorkspace=true;
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftPictureWorkspaceOwnQA";
        q(RegisterClassW(&wc)!=0,"actual app window class");
        HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private picture workspace",WS_OVERLAPPEDWINDOW,0,0,1280,835,nullptr,nullptr,wc.hInstance,&a);
        q(w!=nullptr,"actual main fixture");
        ShowWindow(w,SW_SHOWNOACTIVATE);UpdateWindow(w);
        const auto before=pictureSnapshot(a.session);
        shellGeometry(w,a);captureShell(w,a,"picture-workspace-before.bmp");
        SendMessageW(w,WM_KEYDOWN,VK_SPACE,0);SendMessageW(w,WM_KEYDOWN,'N',0);SendMessageW(w,WM_KEYDOWN,'R',0);
        q(!a.running&&pictureSnapshot(a.session)==before,"hidden full shortcuts cannot modify beginner picture");
        click(w,a,Action::WorkspaceView);q(!a.pictureWorkspace&&pictureSnapshot(a.session)==before,"actual Full workspace click preserves picture");
        RECT r{};GetClientRect(w,&r);auto full=layout(a,width(r),height(r));
        q(full.btn.size()>40&&std::any_of(full.btn.begin(),full.btn.end(),[](auto b){return b.action==Action::FreshPicture;}),"full workspace retains existing actions");
        SendMessageW(w,WM_KEYDOWN,VK_F2,0);q(a.pictureWorkspace&&pictureSnapshot(a.session)==before,"F2 returns without picture changes");
        click(w,a,Action::PictureChanges);q(a.pictureChanges.enabled()&&pictureSnapshot(a.session)==before,"ordinary changes toggle is read only");
        click(w,a,Action::PictureChanges);q(!a.pictureChanges.enabled(),"ordinary changes toggle restores palette");
        Edit trial{&a,w,nullptr,before};edit=&trial;auto timer=SetTimer(nullptr,0,20,tick);q(timer!=0,"own-thread modal timer");
        click(w,a,Action::FreshPicture);KillTimer(nullptr,timer);edit=nullptr;
        if(!trial.error.empty())throw std::runtime_error(trial.error);
        q(trial.phase==2&&a.session.lab().reference().cells==trial.expected&&a.session.lab().tick()==0,"direct actual modal accepts exact new picture");
        q(a.message=="Drawing accepted. Save it to keep a file.","plain next-action status after acceptance");
        const auto accepted=pictureSnapshot(a.session);std::istringstream inSave(accepted);bool legacy=false;
        q(pictureSnapshot(Session::load(inSave,legacy))==accepted&&!legacy,"actual accepted picture canonical reopen");
        UpdateWindow(w);captureShell(w,a,"picture-workspace-after.bmp");
        q(SetWindowPos(w,nullptr,0,0,1160,775,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)!=0,"minimum size actual shell");
        UpdateWindow(w);shellGeometry(w,a);captureShell(w,a,"picture-workspace-compact.bmp");
        DestroyWindow(w);receipt<<"PASS "<<checks<<" native main picture workspace checks\n";return 0;
    }catch(const std::exception& ex){receipt<<"STOP "<<ex.what()<<'\n';return 1;}
}

