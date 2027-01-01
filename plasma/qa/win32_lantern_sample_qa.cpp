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

struct Trial {
    App* app{};HWND owner{},editor{};std::string before,err;
    bool cancel=true,direct=false;int phase=0;std::vector<Material> expected;
};
Trial* live=nullptr;
BOOL CALLBACK ownDialog(HWND w,LPARAM){
    if(!live||!IsWindowVisible(w))return TRUE;
    auto& f=*live;
    const auto title=name(w);
    try{
      if(title=="Start here - your first picture"&&GetWindow(w,GW_OWNER)==f.owner&&f.phase==0){
        q(name(GetDlgItem(w,420))=="Try sample..."&&IsWindowEnabled(GetDlgItem(w,420)),"actual guide offers independent sample");
        q(pictureSnapshot(f.app->session)==f.before,"opening guide leaves active picture unchanged");
        q(ownCapture(w,"lantern-guide.bmp"),"actual guide capture");
        f.phase=1;PostMessageW(w,WM_COMMAND,420,0);return TRUE;
      }
      if(title=="Lantern Valley - separate sample"&&GetWindow(w,GW_OWNER)==f.owner&&f.phase==1){
        f.editor=w;auto* edit=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(w,DWLP_USER));
        q(edit&&edit->beginnerSample&&edit->preview&&name(GetDlgItem(w,IDOK))=="Keep sample...","actual separate sample editor and explicit keep");
        const auto initial=edit->preview->picture;
        q(initial.width==96&&initial.height==58&&edit->draft.operations().size()==26&&edit->preview->changedCoordinates>1000,"original motif is a full sized editable palette draft");
        q(pictureSnapshot(f.app->session)==f.before,"sample preview never mutates active picture");
        q(ownCapture(w,f.cancel?"lantern-preview.bmp":"lantern-preview-confirm.bmp"),"actual sample preview capture");
        verifyPreviewSamples(w,initial,f.cancel?"lantern-preview.bmp":"lantern-preview-confirm.bmp");
        SendMessageW(w,WM_COMMAND,331,0);q(edit->preview->picture!=initial&&edit->draft.canRedo(),"ordinary Undo removes last sample stroke");
        SendMessageW(w,WM_COMMAND,332,0);q(edit->preview->picture==initial,"ordinary Redo restores sample");
        f.expected=initial.cells;
        const auto newColour=static_cast<Material>((unsigned(initial.at(0,0))+1)%material_count);
        for(int y=0;y<3;++y)for(int x=0;x<5;++x)f.expected[std::size_t(y)*initial.width+x]=newColour;
        const std::string fields[]={"rect","0","0","5","3",std::to_string(unsigned(newColour)),"any","single"};
        for(int i=0;i<8;++i)SetWindowTextA(GetDlgItem(w,300+i),fields[i].c_str());
        SendMessageW(w,WM_COMMAND,330,0);
        q(edit->preview->picture.cells==f.expected,"sample accepts ordinary new shape edit");
        q(pictureSnapshot(f.app->session)==f.before,"sample edit still separate from active picture");
        f.phase=f.cancel?4:2;PostMessageW(w,WM_COMMAND,f.cancel?IDCANCEL:IDOK,0);return TRUE;
      }
      if(title=="Confirm separate sample"&&GetWindow(w,GW_OWNER)==f.editor&&f.phase==2){
        q(pictureSnapshot(f.app->session)==f.before,"explicit keep confirmation still leaves owner's active picture unchanged");
        f.phase=3;PostMessageW(w,WM_COMMAND,IDOK,0);return TRUE;
      }
    }catch(const std::exception& e){f.err=e.what();f.phase=99;PostMessageW(w,WM_COMMAND,IDCANCEL,0);if(f.editor&&w!=f.editor)PostMessageW(f.editor,WM_COMMAND,IDCANCEL,0);}
    return TRUE;
}
VOID CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),ownDialog,0);}
}
int main(){
    receipt.open("lantern-valley-native-qa.txt");
    try{
        HDESK desk=CreateDesktopW((L"SiftLanternQA-"+std::to_wstring(GetCurrentProcessId())).c_str(),nullptr,nullptr,0,
          DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
        q(desk&&SetThreadDesktop(desk),"created and bound own private desktop");
        auto input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);const auto in=desktopName(input),own=desktopName(GetThreadDesktop(GetCurrentThreadId()));if(input)CloseDesktop(input);
        q(!in.empty()&&!own.empty()&&in!=own,"not user input desktop");
        SetProcessDPIAware();App a;a.pictureWorkspace=true;
        // Start with a distinct active user picture, not the sample default.
        auto draft=FreshPictureDraft::begin(a.session);q(bool(draft),"active fresh fixture");
        examples::PictureStroke activeStroke{5,5,5,5};activeStroke.paint=static_cast<Material>(3);
        q(draft->add(activeStroke)&&draft->accept(a.session,true),"distinct canonical active picture");
        const auto original=pictureSnapshot(a.session);
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftLanternOwnQA";
        q(RegisterClassW(&wc)!=0,"register actual app fixture");
        HWND w=CreateWindowW(wc.lpszClassName,L"Sift fictional picture QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
        q(w!=nullptr&&!IsWindowVisible(w),"actual owner window hidden");
        Trial cancel{&a,w,nullptr,original};live=&cancel;
        auto timer=SetTimer(nullptr,0,20,tick);q(timer!=0,"own-thread modal timer");
        SendMessageW(w,WM_KEYDOWN,VK_F1,0);
        KillTimer(nullptr,timer);live=nullptr;
        if(!cancel.err.empty())throw std::runtime_error(cancel.err);
        q(cancel.phase==4&&pictureSnapshot(a.session)==original&&a.message=="Sample closed. Your current picture is unchanged.",
          "actual normal F1 -> Try sample -> Cancel leaves active picture byte-identical");
        // Exercise the same actual sample editor and confirmation, then the
        // existing Session serializer into a private test file. The system
        // Save dialog is not automated; production only opens it after keep.
        Session sample;Trial accept{&a,w,nullptr,original};accept.cancel=false;accept.direct=true;accept.phase=1;live=&accept;
        timer=SetTimer(nullptr,0,20,tick);q(timer!=0,"own-thread sample keep timer");
        const bool kept=editLanternValley(w,sample);KillTimer(nullptr,timer);live=nullptr;
        if(!accept.err.empty())throw std::runtime_error(accept.err);
        q(kept&&accept.phase==3&&sample.lab().reference().cells==accept.expected&&sample.lab().section().cells==accept.expected,"confirmed separate sample equals exact edited preview");
        const auto canonical=pictureSnapshot(sample);
        {std::ofstream out("lantern-valley-private.siftplasma");sample.save(out);q(bool(out),"actual separate sample serialized");}
        std::ifstream inFile("lantern-valley-private.siftplasma");bool legacy=false;
        q(pictureSnapshot(Session::load(inFile,legacy))==canonical&&!legacy,"separate sample actual saved file reopens byte exactly");
        q(pictureSnapshot(a.session)==original,"sample keep and file save do not change active canvas");
        // Guide's independent action must remain enabled if editing active
        // picture is unavailable; exercise actual native dialog controls.
        BeginnerGuideDialog locked{false};NativeAuthorTemplate t;t.dialog.cy=198;
        HWND guide=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,w,beginnerGuideProc,reinterpret_cast<LPARAM>(&locked));
        q(guide&&!IsWindowEnabled(GetDlgItem(guide,417))&&IsWindowEnabled(GetDlgItem(guide,420)),"sample enabled even when active editor is unavailable");
        DestroyWindow(guide);DestroyWindow(w);receipt<<"PASS "<<checks<<" sample modal checks\n";return 0;
    }catch(const std::exception& e){receipt<<"STOP "<<e.what()<<" win32 "<<GetLastError()<<'\n';return 1;}
}
