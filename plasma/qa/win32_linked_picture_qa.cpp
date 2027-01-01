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
    const auto linked=workspacePictureComparison(a.session.lab().reference(),a.session.lab().section(),
        l.originalImage,l.currentImage,a.mouseX,a.mouseY);
    if(linked.linked){
        const auto* data=static_cast<std::uint32_t*>(bits);
        const auto pix=[&](int x,int y){return data[std::size_t(origin.y-wr.top+y)*ww+origin.x-wr.left+x]&0xffffff;};
        const COLORREF cc=linked.before==linked.after?accent:RGB(250,201,84);
        const std::uint32_t expected=(GetRValue(cc)<<16)|(GetGValue(cc)<<8)|GetBValue(cc);
        for(auto im:{l.originalImage,l.currentImage}){
            int x=im.left+(2*linked.x+1)*width(im)/(2*a.session.lab().reference().width);
            int y=im.top+(2*linked.y+1)*height(im)/(2*a.session.lab().reference().height);
            q(pix(x,im.top-3)==expected&&pix(im.left-3,y)==expected,"actual synchronized outside-image notch pixels");
        }
    }
    BITMAPFILEHEADER bf{};bf.bfType=0x4d42;bf.bfOffBits=sizeof(bf)+sizeof(BITMAPINFOHEADER);bf.bfSize=bf.bfOffBits+ww*hh*4;
    std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&bf),sizeof(bf));f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(bi.bmiHeader));f.write(reinterpret_cast<const char*>(bits),ww*hh*4);f.close();
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);q(bool(f),"actual shell capture saved");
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
    receipt.open("linked-picture-native-qa.txt");
    try{
        HDESK desk=CreateDesktopW((L"SiftLinkedPictureQA-"+std::to_wstring(GetCurrentProcessId())).c_str(),nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk&&SetThreadDesktop(desk)!=0,"own private desktop created and bound");
        HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto in=deskName(input),own=deskName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!in.empty()&&!own.empty()&&in!=own,"own desktop differs from input desktop");
        SetProcessDPIAware();App a;a.pictureWorkspace=true;
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftLinkedPictureOwnQA";
        q(RegisterClassW(&wc)!=0,"actual app window class");
        HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private picture workspace",WS_OVERLAPPEDWINDOW,0,0,1280,835,nullptr,nullptr,wc.hInstance,&a);
        q(w!=nullptr,"actual main fixture");
        ShowWindow(w,SW_SHOWNOACTIVATE);UpdateWindow(w);
        const auto before=pictureSnapshot(a.session);
        RECT cr{};GetClientRect(w,&cr);auto l=layout(a,width(cr),height(cr));
        const auto& reference=a.session.lab().reference();
        Section changed=reference;changed.cells[0]=static_cast<Material>((unsigned(changed.cells[0])+1)%material_count);
        changed.cells.back()=static_cast<Material>((unsigned(changed.cells.back())+1)%material_count);
        auto c=workspacePictureComparison(reference,changed,l.originalImage,l.currentImage,l.originalImage.left,l.originalImage.top);
        q(c.aligned&&c.linked&&c.x==0&&c.y==0&&c.changed==2&&c.before==reference.cells[0]&&c.after==changed.cells[0],
          "exact full-grid difference and linked distinct colour IDs");
        c=workspacePictureComparison(reference,changed,l.originalImage,l.currentImage,l.currentImage.right-1,l.currentImage.bottom-1);
        q(c.linked&&c.x==reference.width-1&&c.y==reference.height-1&&c.before==reference.cells.back()&&c.after==changed.cells.back(),
          "right pane opposite edge maps to matching last pixel");
        auto otherGrid=changed;--otherGrid.width;
        q(!workspacePictureComparison(reference,otherGrid,l.originalImage,l.currentImage,l.originalImage.left,l.originalImage.top).aligned,
          "unequal grids refuse correspondence");
        q(!workspacePictureComparison(reference,changed,l.originalImage,l.currentImage,-1,-1).linked,"outside cursor clears link");
        auto hover=[&](RECT image,int x,int y){
            const auto& reference=a.session.lab().reference();
            SendMessageW(w,WM_MOUSEMOVE,0,MAKELPARAM(image.left+(2*x+1)*width(image)/(2*reference.width),
                  image.top+(2*y+1)*height(image)/(2*reference.height)));UpdateWindow(w);
        };
        hover(l.originalImage,23,16);
        c=workspacePictureComparison(reference,a.session.lab().section(),l.originalImage,l.currentImage,a.mouseX,a.mouseY);
        q(c.linked&&c.x==23&&c.y==16&&c.changed==0&&c.before==c.after,"ordinary left hover produces exact matching coordinate");
        captureShell(w,a,"linked-picture-left.bmp");
        hover(l.currentImage,23,16);
        c=workspacePictureComparison(reference,a.session.lab().section(),l.originalImage,l.currentImage,a.mouseX,a.mouseY);
        q(c.linked&&c.x==23&&c.y==16,"ordinary right hover same exact coordinate");
        captureShell(w,a,"linked-picture-right.bmp");
        q(pictureSnapshot(a.session)==before,"linked hover leaves exact session bytes");
        SendMessageW(w,WM_MOUSELEAVE,0,0);
        q(a.mouseX==-1&&a.mouseY==-1,"native mouse leave clears linked cursor");
        click(w,a,Action::PictureChanges);q(a.pictureChanges.enabled()&&pictureSnapshot(a.session)==before,"existing changes toggle read-only");
        click(w,a,Action::PictureChanges);q(!a.pictureChanges.enabled(),"existing changes toggle off");
        Edit trial{&a,w,nullptr,before};edit=&trial;auto timer=SetTimer(nullptr,0,20,tick);q(timer!=0,"own-thread modal timer");
        click(w,a,Action::FreshPicture);KillTimer(nullptr,timer);edit=nullptr;
        if(!trial.error.empty())throw std::runtime_error(trial.error);
        q(trial.phase==2&&a.session.lab().reference().cells==trial.expected&&a.session.lab().tick()==0,"direct actual modal accepts exact new picture");
        q(a.message=="Drawing accepted. Save it to keep a file.","plain next-action status after acceptance");
        const auto accepted=pictureSnapshot(a.session);std::istringstream inSave(accepted);bool legacy=false;
        q(pictureSnapshot(Session::load(inSave,legacy))==accepted&&!legacy,"actual accepted picture canonical reopen");
        q(SetWindowPos(w,nullptr,0,0,1160,775,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)!=0,"compact size actual shell");
        GetClientRect(w,&cr);l=layout(a,width(cr),height(cr));
        hover(l.currentImage,2,1);
        c=workspacePictureComparison(a.session.lab().reference(),a.session.lab().section(),l.originalImage,l.currentImage,a.mouseX,a.mouseY);
        q(c.linked&&c.x==2&&c.y==1&&c.changed==0&&c.before==c.after,"edited canonical picture links at compact size");
        captureShell(w,a,"linked-picture-compact.bmp");
        q(pictureSnapshot(a.session)==accepted,"compact link preserves accepted canonical bytes");
        SendMessageW(w,WM_KEYDOWN,VK_F2,0);q(!a.pictureWorkspace&&pictureSnapshot(a.session)==accepted,"F2 full workspace remains unchanged");
        SendMessageW(w,WM_KEYDOWN,VK_F2,0);q(a.pictureWorkspace&&pictureSnapshot(a.session)==accepted,"F2 returns without edits");
        DestroyWindow(w);receipt<<"PASS "<<checks<<" native main picture workspace checks\n";return 0;
    }catch(const std::exception& ex){receipt<<"STOP "<<ex.what()<<'\n';return 1;}
}

