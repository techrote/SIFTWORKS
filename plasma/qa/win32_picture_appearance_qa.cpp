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
void verifyPreviewSamples(HWND w,const Section& picture,const char* path){
    std::ifstream f(path,std::ios::binary);BITMAPFILEHEADER bf{};BITMAPINFOHEADER bi{};
    f.read(reinterpret_cast<char*>(&bf),sizeof(bf));f.read(reinterpret_cast<char*>(&bi),sizeof(bi));
    q(f&&bf.bfType==0x4d42&&bi.biHeight<0&&bi.biBitCount==32,"actual captured image is top-down RGB bitmap");
    const int ww=bi.biWidth,hh=-bi.biHeight;
    std::vector<std::uint32_t> data(std::size_t(ww)*hh);f.seekg(bf.bfOffBits);f.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size()*4));
    q(bool(f),"actual capture pixel bytes read");
    RECT window{};GetWindowRect(w,&window);POINT origin{0,0};ClientToScreen(w,&origin);
    auto r=picturePreviewRect(w);InflateRect(&r,-2,-2);
    const double scale=std::min(double(width(r))/picture.width,double(height(r))/picture.height);
    const int iw=std::max(1,int(picture.width*scale)),ih=std::max(1,int(picture.height*scale));
    const int x0=origin.x-window.left+r.left+(width(r)-iw)/2,y0=origin.y-window.top+r.top+(height(r)-ih)/2;
    unsigned matched=0;
    for(int y=0;y<picture.height;++y)for(int x=0;x<picture.width;++x){
        const int sx=x0+(2*x+1)*iw/(2*picture.width),sy=y0+(2*y+1)*ih/(2*picture.height);
        const auto c=matColor(picture.at(x,y));const std::uint32_t rgb=(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
        if(sx>=0&&sx<ww&&sy>=0&&sy<hh&&(data[std::size_t(sy)*ww+sx]&0xffffff)==rgb)++matched;
    }
    receipt<<"Preview actual image "<<iw<<"x"<<ih<<" exact cell-centre colour samples "<<matched<<"/"<<picture.cells.size()<<'\n';
    q(matched==picture.cells.size(),"actual GDI preview preserves every sampled palette cell colour");
}
void verifyDrawingControls(HWND wnd,const PictureDialog& d){
    RECT client{};GetClientRect(wnd,&client);
    for(const auto& item:d.positions){
        RECT r{};q(GetWindowRect(item.control,&r)!=0,"actual layout control bounds");
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(wnd,&a);ScreenToClient(wnd,&b);
        q(a.x>=0&&a.y>=0&&b.x<=client.right&&b.y<=client.bottom,"actual layout control fits client");
    }
}
struct Trial {
    App* app{};HWND owner{},editor{};std::string before,err;bool closeOnly=false;
    bool guideCapture=false,editorCapture=false;int phase=0;std::vector<Material> expected;
};
Trial* live=nullptr;
BOOL CALLBACK ownDialog(HWND w,LPARAM){
    if(!live||!IsWindowVisible(w))return TRUE;
    auto& f=*live;
    const auto title=name(w);
    try{
      if(title=="Start here - your first picture"&&GetWindow(w,GW_OWNER)==f.owner&&f.phase==0){
        q(name(GetDlgItem(w,410))=="1. What am I looking at?"&&name(GetDlgItem(w,412))=="2. Try a drawing, without changing the original"&&name(GetDlgItem(w,414))=="3. Keep it only when you like it","actual guide headings");
        q(name(GetDlgItem(w,417))=="Edit picture..."&&name(GetDlgItem(w,418))=="Open saved..."&&name(GetDlgItem(w,419))=="Save current...","actual first-step action labels");
        q(pictureSnapshot(f.app->session)==f.before,"guide leaves picture unchanged");
        f.guideCapture=ownCapture(w,f.closeOnly?"guide-f1.bmp":"guide-click.bmp");
        f.phase=f.closeOnly?4:1;PostMessageW(w,WM_COMMAND,f.closeOnly?IDCANCEL:417,0);return TRUE;
      }
      if(title=="Fresh fictional colour picture"&&GetWindow(w,GW_OWNER)==f.owner&&f.phase==1){
        f.editor=w;auto* d=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(w,DWLP_USER));
        q(d&&d->preview,"guide Edit opens actual drawing editor");
        auto source=d->preview->picture;f.expected=source.cells;
        auto colour=static_cast<Material>((unsigned(source.at(0,0))+1)%material_count);
        for(int y=0;y<3;++y)for(int x=0;x<5;++x)f.expected[std::size_t(y)*source.width+x]=colour;
        const std::string fields[]={"rect","0","0","5","3",std::to_string(unsigned(colour)),"any","single"};
        for(int i=0;i<8;++i)SetWindowTextA(GetDlgItem(w,300+i),fields[i].c_str());
        SendMessageW(w,WM_COMMAND,330,0);
        q(d->preview->picture.cells==f.expected&&d->draft.operations().size()==1,"ordinary beginner rectangle preview exact");
        q(pictureSnapshot(f.app->session)==f.before,"preview has not committed");
        SendMessageW(w,WM_COMMAND,331,0);q(d->preview->picture==source&&d->draft.canRedo(),"ordinary Undo restores draft");
        SendMessageW(w,WM_COMMAND,332,0);q(d->preview->picture.cells==f.expected,"ordinary Redo restores proposed picture");
        verifyDrawingControls(w,*d);
        const auto small=picturePreviewRect(w);
        f.editorCapture=ownCapture(w,"guide-drawing.bmp");
        q(f.editorCapture,"actual default drawing capture");
        verifyPreviewSamples(w,d->preview->picture,"guide-drawing.bmp");
        RECT wr{};GetWindowRect(w,&wr);
        q(SetWindowPos(w,nullptr,0,0,width(wr)+120,height(wr)+80,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)!=0,"resize ordinary editor on private desktop");
        const auto large=picturePreviewRect(w);
        q(width(large)>=width(small)+100&&height(large)>=height(small)+60,"responsive preview expands with client");
        verifyDrawingControls(w,*d);
        q(ownCapture(w,"guide-drawing-expanded.bmp"),"actual expanded drawing capture");
        verifyPreviewSamples(w,d->preview->picture,"guide-drawing-expanded.bmp");
        f.phase=2;PostMessageW(w,WM_COMMAND,IDOK,0);return TRUE;
      }
      if(title=="Confirm fresh fictional drawing"&&GetWindow(w,GW_OWNER)==f.editor&&f.phase==2){
        q(pictureSnapshot(f.app->session)==f.before,"real confirmation still uncommitted");
        f.phase=3;PostMessageW(w,WM_COMMAND,IDOK,0);return TRUE;
      }
    }catch(const std::exception& e){f.err=e.what();f.phase=99;PostMessageW(w,WM_COMMAND,IDCANCEL,0);if(f.editor&&w!=f.editor)PostMessageW(f.editor,WM_COMMAND,IDCANCEL,0);}
    return TRUE;
}
VOID CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),ownDialog,0);}
Trial run(App& a,HWND w,bool f1){
    Trial t;t.app=&a;t.owner=w;t.before=pictureSnapshot(a.session);t.closeOnly=f1;live=&t;
    const auto id=SetTimer(nullptr,0,20,tick);q(id!=0,"own-thread modal timer");
    if(f1)SendMessageW(w,WM_KEYDOWN,VK_F1,0);
    else{RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));auto button=std::find_if(l.btn.begin(),l.btn.end(),[](const auto& b){return b.action==Action::BeginnerGuide;});q(button!=l.btn.end(),"actual title button available");SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((button->box.left+button->box.right)/2,(button->box.top+button->box.bottom)/2));}
    KillTimer(nullptr,id);live=nullptr;
    if(!t.err.empty())throw std::runtime_error(t.err);
    q(t.phase==(f1?4:3),"ordinary guide route completed");return t;
}
}
int main(){
    receipt.open("native-guide-modal-qa.txt");
    try{
        const auto id=std::to_wstring(GetCurrentProcessId());
        HDESK desk=CreateDesktopW((L"SiftPictureQA-"+id).c_str(),nullptr,nullptr,0,
          DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk!=nullptr,"created private test desktop");
        q(SetThreadDesktop(desk)!=0,"test thread bound to private desktop");
        auto input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto inputName=desktopName(input),ownName=desktopName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!inputName.empty()&&!ownName.empty()&&inputName!=ownName,"private desktop is not user input desktop");
        SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftBeginnerGuideOwnQA";
        q(RegisterClassW(&wc)!=0,"register actual app fixture");
        HWND w=CreateWindowW(wc.lpszClassName,L"Sift fictional picture QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
        q(w!=nullptr&&!IsWindowVisible(w),"actual owner window hidden");
        const auto ctrl=run(a,w,true);q(pictureSnapshot(a.session)==ctrl.before,"F1 guide close preserves canonical picture");
        const auto edit=run(a,w,false);q(a.session.lab().reference().cells==edit.expected&&a.session.lab().tick()==0,"actual confirmed canvas equals preview");
        const auto accepted=pictureSnapshot(a.session);std::istringstream in(accepted);bool legacy=false;
        q(!legacy&&pictureSnapshot(Session::load(in,legacy))==accepted&&!legacy,"canonical saved picture reopens byte exactly");
        receipt<<"Actual captures "<<ctrl.guideCapture<<" "<<edit.guideCapture<<" "<<edit.editorCapture<<'\n';
        DestroyWindow(w);receipt<<"PASS "<<checks<<" normal-modal checks\n";return 0;
    }catch(const std::exception& e){receipt<<"STOP "<<e.what()<<" win32 "<<GetLastError()<<'\n';return 1;}
}

