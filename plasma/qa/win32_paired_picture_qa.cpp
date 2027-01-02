// SPDX-License-Identifier: GPL-3.0-only
// Own-app, isolated Windows QA: no external-window automation or physical input.
#include "../app/windows.cpp"
#include <functional>
#include <set>
#include <iostream>
namespace {
unsigned checks=0;
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string state(const App& a){std::ostringstream o;a.session.save(o);return o.str();}
bool samePlan(const std::optional<PairPlan>& p,int left,int right,int span,bool reflect){
    return p&&p->left.begin==left&&p->right.begin==right&&p->left.end-left==span&&p->right.end-right==span&&
        (p->orientation==processes::PairOrientation::Reflected)==reflect;
}
void ownClick(HWND w,int x,int y){SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessageW(w,WM_LBUTTONUP,0,MAKELPARAM(x,y));}
void ownAction(HWND w,App& a,Action action){
    RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
    auto b=std::find_if(l.btn.begin(),l.btn.end(),[&](auto x){return x.action==action;});
    require(b!=l.btn.end()&&b->box.right<=r.right&&b->box.bottom<=r.bottom,"action fits actual minimum layout");
    ownClick(w,(b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2);
}
struct Frame {
    int w,h;BITMAPINFO bi{};HDC dc{};void* bits{};HBITMAP bmp{};HGDIOBJ old{};
    Frame(int width,int height):w(width),h(height){
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr);bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!dc||!bmp||!bits)throw std::runtime_error("GDI frame allocation");
        old=SelectObject(dc,bmp);
    }
    ~Frame(){SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);}
    bool save(const char* path){GdiFlush();BITMAPFILEHEADER head{};head.bfType=0x4d42;
        head.bfOffBits=sizeof(head)+sizeof(BITMAPINFOHEADER);head.bfSize=head.bfOffBits+w*h*4;
        std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&head),sizeof(head));
        f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(reinterpret_cast<const char*>(bits),w*h*4);return bool(f);}
    COLORREF pixel(POINT p)const{return GetPixel(dc,p.x,p.y);}
};
struct ModalCase {
    HWND owner{};int phase=0;
    bool active=false,reflect=false,cancel=false,turnOff=false,invalidDraft=false,fit=false,tab=false,dialogCapture=false;
};
ModalCase* current=nullptr;
BOOL CALLBACK ownedModal(HWND d,LPARAM){
    if(!current||!IsWindowVisible(d))return TRUE;
    auto& q=*current;char title[128]{};GetWindowTextA(d,title,int(sizeof title));
    const std::string name=title;
    if(GetWindow(d,GW_OWNER)!=q.owner||name!="Paired virtual picture motifs - view only"||q.phase)return TRUE;
    RECT client{};GetClientRect(d,&client);q.fit=true;
    std::vector<int> ids{210,211,212,213,IDOK,IDCANCEL};if(q.active)ids.push_back(IDNO);
    for(int id:ids){
        HWND h=GetDlgItem(d,id);RECT r{};
        if(!h||!GetWindowRect(h,&r)){q.fit=false;continue;}
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(d,&a);ScreenToClient(d,&b);
        q.fit&=a.x>=0&&a.y>=0&&b.x<=client.right&&b.y<=client.bottom&&b.x>a.x&&b.y>a.y;
    }
    q.fit&=(GetDlgItem(d,IDNO)!=nullptr)==q.active;
    HWND first=GetNextDlgTabItem(d,nullptr,FALSE),next=first;std::set<HWND> visited;
    while(next&&visited.insert(next).second&&visited.size()<=8)next=GetNextDlgTabItem(d,next,FALSE);
    q.tab=visited.size()==ids.size()&&next==first;
    if(q.turnOff){q.phase=1;PostMessageW(d,WM_COMMAND,IDNO,0);return TRUE;}
    SetWindowTextA(GetDlgItem(d,210),q.cancel?"3":"9");
    SetWindowTextA(GetDlgItem(d,211),q.invalidDraft?"20":"45");
    SetWindowTextA(GetDlgItem(d,212),"18");
    HWND check=GetDlgItem(d,213);
    SendMessageW(check,BM_SETCHECK,q.reflect?BST_CHECKED:BST_UNCHECKED,0);
    if(!q.cancel&&q.reflect){
        // Render the actual standard modal controls of this fixture only.
        Frame f(width(client),height(client));q.dialogCapture=PrintWindow(d,f.dc,PW_CLIENTONLY)!=0&&f.save("paired-dialog.bmp");
    }
    q.phase=1;PostMessageW(d,WM_COMMAND,q.cancel?IDCANCEL:IDOK,0);return TRUE;
}
VOID CALLBACK modalTick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),ownedModal,0);}
void arm(HWND w,App& a,ModalCase& c){
    c.owner=w;current=&c;const auto t=SetTimer(nullptr,0,20,modalTick);require(t!=0,"own modal timer");
    ownAction(w,a,Action::PairedPictures);KillTimer(nullptr,t);current=nullptr;
    require(c.phase==1&&c.fit&&c.tab,"actual pair controls fit and complete tab cycle");
}
POINT center(RECT image,int x,int y,int w,int h){
    return {image.left+(2*x+1)*width(image)/(2*w),image.top+(2*y+1)*height(image)/(2*h)};
}
void hover(HWND window,POINT p){SendMessageW(window,WM_MOUSEMOVE,0,MAKELPARAM(p.x,p.y));}
constexpr COLORREF colors[]={RGB(78,153,107),RGB(236,178,72),RGB(77,206,218),RGB(189,133,224)};
}
int main()try{
    HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS), own=GetThreadDesktop(GetCurrentThreadId());
    auto deskName=[](HDESK d){wchar_t n[256]{};DWORD need=0;if(d)GetUserObjectInformationW(d,UOI_NAME,n,sizeof n,&need);return std::wstring(n);};
    auto inputName=deskName(input),ownName=deskName(own);if(input)CloseDesktop(input);
    require(!ownName.empty()&&!inputName.empty()&&ownName!=inputName,"isolated non-input desktop required");
    SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftworksPairOwnQA";
    require(RegisterClassW(&wc)!=0,"register own fixture");
    HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private paired QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
    require(w!=nullptr,"minimum native window");RECT client{};GetClientRect(w,&client);
    const int ww=width(client),hh=height(client);std::ofstream evidence("win32-paired-picture-qa.txt");
    evidence<<"DPI "<<GetDpiForWindow(w)<<" minimum-client "<<ww<<"x"<<hh<<"\n";
    examples::GalleryDrawing picture;picture.right=picture.left;
    require(a.session.authorGallery(picture),"matched fictional color drawing");
    const auto before=state(a);ModalCase cancel;cancel.cancel=true;
    arm(w,a,cancel);require(!a.pairedPictures.enabled()&&state(a)==before,"cancel leaves inactive view and canonical bytes");
    ModalCase forward;arm(w,a,forward);
    auto* v=a.pairedPictures.view(a.session);require(v&&samePlan(a.pairedPictures.plan(),9,45,18,false)&&v->equality[0]==792,"real modal applies explicit forward pair");
    require(!a.editMask&&!a.editRegions&&!a.filmPatches.enabled()&&state(a)==before,"view-only mode and exact saved bytes");
    ModalCase cancelActive;cancelActive.active=true;cancelActive.cancel=true;cancelActive.reflect=true;cancelActive.invalidDraft=true;
    arm(w,a,cancelActive);require(samePlan(a.pairedPictures.plan(),9,45,18,false)&&state(a)==before,"cancel active edit retains earlier plan");
    ModalCase reflect;reflect.active=true;reflect.reflect=true;
    arm(w,a,reflect);require(reflect.dialogCapture,"actual reflected dialog capture");
    v=a.pairedPictures.view(a.session);require(v&&samePlan(a.pairedPictures.plan(),9,45,18,true)&&v->equality[3]==30,"explicit reflection differs without best-fit");
    auto l=layout(a,ww,hh);const auto& sec=a.session.lab().section();
    Frame summary(ww,hh);render(summary.dc,a,ww,hh);require(summary.save("paired-reflected-summary.bmp"),"actual GDI summary");
    // Read actual rendered color pixels at paired cell centers; no mesh or
    // inferred display. Skip the real saved-window boundary lines if necessary.
    const auto beforeRegions=a.session.regions();std::array<unsigned,4> observed{};unsigned compared=0;
    POINT left{},right{};int row=0,lx=0,rx=0;bool selected=false;
    for(size_t i=0;i<v->pairs.size();++i){
        int col=int(i%v->width),y=int(i/v->width);
        int x1=v->left.begin+col,x2=v->rightColumn(col);
        POINT p1=center(l.currentImage,x1,y,sec.width,sec.height),p2=center(l.currentImage,x2,y,sec.width,sec.height);
        const unsigned cls=unsigned(v->pairs[i].equality);
        if(summary.pixel(p1)==colors[cls]&&summary.pixel(p2)==colors[cls]){
            ++compared;++observed[cls];
            if(cls==3&&!selected){left=p1;right=p2;row=y;lx=x1;rx=x2;selected=true;}
        }
    }
    require(compared>700&&observed[0]>0&&observed[3]>0&&selected,"actual GDI paired class colors agree on both sides");
    const auto gapX=36;auto gap=center(l.currentImage,gapX,5,sec.width,sec.height);
    require(summary.pixel(gap)==matColor(sec.at(gapX,5)),"gap keeps actual fictional stock color");
    auto orig=center(l.originalImage,lx,row,sec.width,sec.height);
    require(summary.pixel(orig)==matColor(a.session.lab().reference().at(lx,row)),"original picture not recolored");
    const auto x=PairedPictureInspection::coordinateAt(*v,lx,row),y=PairedPictureInspection::coordinateAt(*v,rx,row);
    require(x&&y&&x->index==y->index&&x->leftX==lx&&x->rightX==rx,"same reflected coordinate correspondence");
    hover(w,left);Frame leftFrame(ww,hh);render(leftFrame.dc,a,ww,hh);require(leftFrame.save("paired-left-hover.bmp"),"actual left hover GDI");
    hover(w,right);Frame rightFrame(ww,hh);render(rightFrame.dc,a,ww,hh);require(rightFrame.save("paired-right-hover.bmp"),"actual right hover GDI");
    require(state(a)==before&&sameWindows(a.session.regions(),beforeRegions),"hover neither writes save nor measurement windows");
    ownAction(w,a,Action::Step);const auto after=state(a);
    v=a.pairedPictures.view(a.session);require(v&&after!=before&&v->committedEntries==a.session.lab().history().size(),"ordinary virtual picture update rederived");
    hover(w,{0,0});Frame updated(ww,hh);render(updated.dc,a,ww,hh);require(updated.save("paired-committed.bmp"),"actual committed picture GDI");
    require(state(a)==after,"render of updated picture remains read-only");
    ModalCase off;off.active=true;off.turnOff=true;
    arm(w,a,off);require(!a.pairedPictures.enabled()&&state(a)==after,"turn-off retains actual committed canonical bytes");
    evidence<<"PASS "<<checks<<" checks; native pair cancel/apply/reflection/cancel invalid draft/turnoff, six/seven-control tab cycle; actual color pairs "<<compared<<" green "<<observed[0]<<" violet "<<observed[3]<<", selected L("<<lx<<","<<row<<") R("<<rx<<","<<row<<"). No foreground, real equipment or physical process claim.\n";
    DestroyWindow(w);return evidence?0:2;
}catch(const std::exception& e){std::ofstream out("win32-paired-picture-failure.txt");out<<checks<<": "<<e.what()<<"\n";return 1;}
