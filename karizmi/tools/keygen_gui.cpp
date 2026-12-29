// SPDX-License-Identifier: GPL-3.0-or-later
#include "license_issue.h"
#include "keygen_resources.h"
#include "issuer_gui.h"
#include <windows.h>
#include <commdlg.h>
#include <botan/secmem.h>
#include <thread>
#include <vector>
#include <functional>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
namespace {
constexpr UINT Finished=WM_APP+1;
constexpr int Width=700,Height=712;
struct Item { HWND window;int x,y,w,h,mode;bool heading; };
struct Window {
    HWND keys[4]{},issue[7]{},status{},installation{},action{},test{},duration{},hint{};HFONT font{},heading{};
    HBRUSH background=CreateSolidBrush(RGB(248,246,252));
    std::vector<Item> items;std::thread worker;std::wstring result;
    std::vector<uint8_t> expectedKey;
    int mode=1,dpi=96,scrollX=0,scrollY=0;bool busy=false,success=false,layingOut=false;
    ~Window(){if(worker.joinable())worker.join();DeleteObject(font);DeleteObject(heading);DeleteObject(background);}
};
std::wstring wide(std::string_view s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);std::wstring r(n,L'\0');MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),r.data(),n);return r;}
std::string utf8(const std::wstring& s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);if(!n)throw std::runtime_error("Invalid text.");std::string r(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),r.data(),n,nullptr,nullptr);return r;}
std::wstring value(HWND edit){int n=GetWindowTextLengthW(edit);std::wstring s(n+1,L'\0');GetWindowTextW(edit,s.data(),n+1);s.resize(n);return s;}
Botan::secure_vector<uint8_t> secret(HWND edit){
    Botan::secure_vector<wchar_t> input(257);int length=GetWindowTextW(edit,input.data(),int(input.size()));Botan::secure_vector<uint8_t> bytes;
    for(int i=0;i<length;++i){auto c=input[i];if(c<32 || c>=127)throw std::runtime_error("Use printable ASCII characters in the passphrase.");bytes.push_back(uint8_t(c));}
    if(bytes.size()<12)throw std::runtime_error("Enter a passphrase of at least 12 printable ASCII characters.");return bytes;
}
void layout(Window& ui){
    if(ui.layingOut || ui.items.empty())return;ui.layingOut=true;
    HWND owner=GetParent(ui.items.front().window);
    for(int i=0;i<2;++i){RECT area{};GetClientRect(owner,&area);
        SCROLLINFO horizontal{sizeof(horizontal),SIF_RANGE|SIF_PAGE|SIF_POS};horizontal.nMax=MulDiv(Width,ui.dpi,96)-1;horizontal.nPage=UINT(area.right);horizontal.nPos=ui.scrollX;SetScrollInfo(owner,SB_HORZ,&horizontal,TRUE);
        SCROLLINFO vertical{sizeof(vertical),SIF_RANGE|SIF_PAGE|SIF_POS};vertical.nMax=MulDiv(Height,ui.dpi,96)-1;vertical.nPage=UINT(area.bottom);vertical.nPos=ui.scrollY;SetScrollInfo(owner,SB_VERT,&vertical,TRUE);
    }
    ui.scrollX=GetScrollPos(owner,SB_HORZ);ui.scrollY=GetScrollPos(owner,SB_VERT);
    auto font=CreateFontW(-MulDiv(10,ui.dpi,72),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    auto heading=CreateFontW(-MulDiv(19,ui.dpi,72),0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    for(auto& item:ui.items){auto px=[&](int n){return MulDiv(n,ui.dpi,96);};MoveWindow(item.window,px(item.x)-ui.scrollX,px(item.y)-ui.scrollY,px(item.w),px(item.h),TRUE);SendMessageW(item.window,WM_SETFONT,reinterpret_cast<WPARAM>(item.heading?heading:font),TRUE);}
    DeleteObject(ui.font);DeleteObject(ui.heading);ui.font=font;ui.heading=heading;
    ui.layingOut=false;InvalidateRect(owner,nullptr,TRUE);
}
void scroll(Window& ui,HWND hwnd,int bar,int code){
    SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(hwnd,bar,&info);int position=info.nPos,step=MulDiv(30,ui.dpi,96);
    switch(code){case SB_LINEUP:position-=step;break;case SB_LINEDOWN:position+=step;break;case SB_PAGEUP:position-=int(info.nPage);break;case SB_PAGEDOWN:position+=int(info.nPage);break;case SB_TOP:position=0;break;case SB_BOTTOM:position=info.nMax;break;case SB_THUMBTRACK:position=info.nTrackPos;break;default:return;}
    if(bar==SB_VERT)ui.scrollY=position;else ui.scrollX=position;layout(ui);
}
bool isTest(const Window& ui){return SendMessageW(ui.test,BM_GETCHECK,0,0)==BST_CHECKED;}
void issueType(Window& ui){
    bool test=isTest(ui);EnableWindow(ui.duration,test && !ui.busy);EnableWindow(ui.issue[3],!test && !ui.busy);EnableWindow(ui.issue[4],!test && !ui.busy);
    std::wstring text=L"Standard: seven-day grace. Renew with the same signing key and installation request.";
    if(test){
        try{auto minutes=karizmi::testLicenseMinutes(utf8(value(ui.duration)));text=L"TEST - no grace. If issued now, expires "+wide(karizmi::licenseDate(karizmi::licenseUtc()+minutes*60))+L". Timer begins at issuance.";}
        catch(...){text=L"Enter a test duration of 1-1440 whole minutes. Test licenses have no grace period.";}
    }
    text+=L"\r\nBuild signing key ID: "+(ui.expectedKey.empty()?std::wstring(L"not configured"):wide(karizmi::licenseKeyFingerprint(ui.expectedKey)));
    SetWindowTextW(ui.hint,text.c_str());
}
void mode(Window& ui,int selected){
    ui.mode=selected;for(auto& item:ui.items)ShowWindow(item.window,item.mode<0 || item.mode==selected?SW_SHOW:SW_HIDE);
    for(auto e:{ui.keys[2],ui.keys[3],ui.issue[6]})SetWindowTextW(e,L"");
    SetWindowTextW(ui.action,selected?L"Issue / renew license":L"Create new key pair");
    CheckDlgButton(GetParent(ui.action),303,BST_UNCHECKED);
    EnableWindow(ui.action,selected || ui.expectedKey.empty());
    SetWindowTextW(ui.status,selected?L"Select your existing signing key and the customer's activation request. Choose the last licensed UTC day.":L"Only create keys for first setup or a planned publisher change. For ordinary renewals choose Issue / renew license.");
    CheckRadioButton(GetParent(ui.action),10,11,selected?11:10);
    issueType(ui);
}
void setBusy(Window& ui,bool busy){ui.busy=busy;for(auto& item:ui.items){int id=GetDlgCtrlID(item.window);if(id>0 && id!=301)EnableWindow(item.window,!busy);}issueType(ui);}
void browse(HWND owner,Window& ui,int field){
    bool save=ui.mode==0 || field==5;HWND target=ui.mode?ui.issue[field]:ui.keys[field];
    const wchar_t* extension=ui.mode?(field==0?L"pem":field==1?L"kreq":L"klic"):(field==0?L"pem":L"hex");
    const wchar_t* filter=ui.mode?(field==0?L"Encrypted private key (*.pem)\0*.pem\0\0":field==1?L"Activation request (*.kreq)\0*.kreq\0\0":L"Signed license (*.klic)\0*.klic\0\0"):(field==0?L"Encrypted private key (*.pem)\0*.pem\0\0":L"Public verification key (*.hex)\0*.hex\0\0");
    std::vector<wchar_t> path(32768);auto existing=value(target);if(existing.size()<path.size())std::copy(existing.begin(),existing.end(),path.begin());
    if(existing.empty() && save)wcscpy_s(path.data(),path.size(),ui.mode?L"School-license.klic":field==0?L"private-signing.pem":L"public-verification.hex");
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=owner;dialog.lpstrFile=path.data();dialog.nMaxFile=DWORD(path.size());dialog.lpstrFilter=filter;dialog.lpstrDefExt=extension;
    dialog.lpstrTitle=save?L"Choose a new output filename (existing files are preserved)":L"Select an existing file";
    dialog.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return;
    if(save && std::filesystem::exists(path.data()))throw std::runtime_error("That output already exists. Choose a new filename; existing files are never replaced.");
    SetWindowTextW(target,path.data());
    if(ui.mode && field==1){auto id=karizmi::parseActivationRequest(karizmi::readLicenseFile(path.data(),64));SetWindowTextW(ui.installation,(L"Installation: "+wide(karizmi::installationText(id))).c_str());}
}
void start(HWND hwnd,Window& ui,bool checkOnly=false){
    std::function<std::wstring()> operation;
    if(checkOnly){
        auto path=value(ui.issue[0]);if(path.empty())throw std::runtime_error("Select the existing encrypted signing key first.");auto pass=secret(ui.issue[6]);
        operation=[path,pass=std::move(pass),expected=ui.expectedKey]{
            auto key=karizmi::checkedSigningKey(path,pass,expected);
            return L"Signing key verified. Key ID: "+wide(karizmi::licenseKeyFingerprint(key->raw_public_key_bits()))+(expected.empty()?L". This owner build has no configured Teacher key; rebuild both tools with the public key.":L". It matches this build's current key. Teacher's Current verification key ID must be the same. No license was created.");};
    }else if(ui.mode==0){
        if(!ui.expectedKey.empty() && IsDlgButtonChecked(hwnd,303)!=BST_CHECKED)
            throw std::runtime_error("Confirm the rebuild step before creating a new key pair.");
        auto privatePath=value(ui.keys[0]),publicPath=value(ui.keys[1]);if(privatePath.empty() || publicPath.empty())throw std::runtime_error("Choose both key output paths.");
        auto pass=secret(ui.keys[2]),confirmation=secret(ui.keys[3]);if(!karizmi::equalSecret(pass,confirmation))throw std::runtime_error("Passphrases do not match.");
        operation=[privatePath,publicPath,pass=std::move(pass),confirmation=std::move(confirmation)]{
            const auto id=karizmi::generateSigningKeys(privatePath,publicPath,pass,confirmation);
            return L"Keys created. New ID "+wide(id)+L". Back up the encrypted private key. Build Teacher and issuer together with the new public .hex, then open the rebuilt issuer and check this ID.";};
    }else{
        auto privatePath=value(ui.issue[0]),request=value(ui.issue[1]),output=value(ui.issue[5]);
        auto organization=utf8(value(ui.issue[2])),first=utf8(value(ui.issue[3])),last=utf8(value(ui.issue[4]));
        unsigned minutes=isTest(ui)?karizmi::testLicenseMinutes(utf8(value(ui.duration))):0;
        if(privatePath.empty() || request.empty() || output.empty() || organization.empty() || (!minutes && last.empty()))throw std::runtime_error("Select the signing key, activation request and output; enter the organization and expiry date or test duration.");
        if(!minutes){auto begin=first.empty()?(karizmi::licenseUtc()/86400)*86400:karizmi::parseLicenseDate(first);if(karizmi::parseLicenseDate(last)<begin)throw std::runtime_error("Expiry must be on or after the start date.");}
        auto id=karizmi::parseActivationRequest(karizmi::readLicenseFile(request,64));SetWindowTextW(ui.installation,(L"Installation: "+wide(karizmi::installationText(id))).c_str());
        auto pass=secret(ui.issue[6]);
        operation=[privatePath,request,output,organization,first,last,minutes,expected=ui.expectedKey,pass=std::move(pass)]{
            auto license=karizmi::issueLicense(privatePath,request,organization,last,output,pass,first,minutes,expected);
            return L"License saved: "+output+L"\r\n"+(minutes?std::wstring(L"TEST - no grace. Expires "):std::wstring(L"Valid until "))+wide(karizmi::licenseDate(license.expires))+(minutes?L". Timer began at issuance.":L" (exclusive). Grace ends "+wide(karizmi::licenseDate(license.expires+license.grace))+L".")+L" Import the .klic in Teacher.";};
    }
    SetWindowTextW(ui.keys[2],L"");SetWindowTextW(ui.keys[3],L"");SetWindowTextW(ui.issue[6],L"");
    setBusy(ui,true);SetWindowTextW(ui.status,L"Working... Please wait. You can move the window while signing completes.");
    try{ui.worker=std::thread([&ui,hwnd,operation=std::move(operation)]{
        try{ui.result=operation();ui.success=true;}catch(const std::exception& e){ui.result=L"Failed: "+wide(e.what());ui.success=false;}PostMessageW(hwnd,Finished,0,0);
    });}catch(...){setBusy(ui,false);throw;}
}
LRESULT CALLBACK procedure(HWND hwnd,UINT message,WPARAM w,LPARAM l){
    auto* ui=reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(message==WM_NCCREATE){ui=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(ui));}
    if(!ui)return DefWindowProcW(hwnd,message,w,l);
    switch(message){
    case WM_CREATE:{
        auto add=[&](const wchar_t* type,const wchar_t* label,DWORD style,int x,int y,int width,int height,int id,int panel=-1,bool heading=false){
            HWND c=CreateWindowExW(wcscmp(type,L"EDIT")==0?WS_EX_CLIENTEDGE:0,type,label,WS_CHILD|WS_VISIBLE|style,x,y,width,height,hwnd,reinterpret_cast<HMENU>(INT_PTR(id)),nullptr,nullptr);
            ui->items.push_back({c,x,y,width,height,panel,heading});return c;};
        add(L"STATIC",L"Karizmi License Issuer",0,24,18,650,38,0,-1,true);
        add(L"BUTTON",L"Publisher setup / rotation",WS_TABSTOP|BS_AUTORADIOBUTTON|WS_GROUP,24,64,245,30,10);
        add(L"BUTTON",L"Issue / renew license",WS_TABSTOP|BS_AUTORADIOBUTTON,290,64,260,30,11);
        const wchar_t* labels[]={L"New encrypted private-key file (.pem)",L"New public verification file (.hex)",L"New passphrase (12-256 printable ASCII characters)",L"Confirm new passphrase"};
        for(int i=0;i<4;++i){int y=115+i*76;add(L"STATIC",labels[i],0,24,y,650,22,0,0);ui->keys[i]=add(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|(i>=2?ES_PASSWORD:0),24,y+25,i<2?536:650,30,100+i,0);SendMessageW(ui->keys[i],EM_SETLIMITTEXT,i>=2?256:32700,0);if(i<2)add(L"BUTTON",L"Browse...",WS_TABSTOP,570,y+25,104,30,200+i,0);}
        const std::wstring setup=ui->expectedKey.empty()?L"First setup. This issuer has no configured publisher key.":
            L"Current publisher key ID "+wide(karizmi::licenseKeyFingerprint(ui->expectedKey))+L". Keep using it for renewals.";
        add(L"STATIC",(setup+L"\r\nEach new pair has a different ID, even with the same passphrase. Existing builds keep their original keys. Back up the private file and passphrase separately.").c_str(),0,24,425,650,95,0,0);
        if(!ui->expectedKey.empty())
            add(L"BUTTON",L"I will rebuild Teacher and issuer with the new public key.",WS_TABSTOP|BS_AUTOCHECKBOX,24,528,650,38,303,0);
        const wchar_t* issueLabels[]={L"Existing encrypted signing key (.pem)",L"Customer activation request (.kreq)",L"Organization / school name",L"Start date (UTC, YYYY-MM-DD)",L"Last licensed day (UTC, YYYY-MM-DD)",L"New signed license output (.klic)",L"Signing-key passphrase"};
        for(int i=0;i<7;++i){int x=24,y=108,width=650;if(i<3)y+=i*60;else if(i<5){y=330;x=i==3?24:358;width=316;}else y=i==5?393:456;
            add(L"STATIC",issueLabels[i],0,x,y,width,21,0,1);bool picker=i==0 || i==1 || i==5;
            ui->issue[i]=add(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|(i==6?ES_PASSWORD:0),x,y+23,picker?536:width,30,110+i,1);
            SendMessageW(ui->issue[i],EM_SETLIMITTEXT,i==6?256:i==2?128:(i==3 || i==4)?10:32700,0);
            if(picker)add(L"BUTTON",L"Browse...",WS_TABSTOP,570,y+23,104,30,210+i,1);}
        SetWindowTextW(ui->issue[3],wide(karizmi::licenseDate((karizmi::licenseUtc()/86400)*86400).substr(0,10)).c_str());
        ui->test=add(L"BUTTON",L"Test license (no grace)",WS_TABSTOP|BS_AUTOCHECKBOX,24,287,310,30,120,1);
        add(L"STATIC",L"Duration (minutes)",0,358,291,170,22,0,1);
        ui->duration=add(L"EDIT",L"30",WS_TABSTOP|ES_NUMBER|ES_AUTOHSCROLL,536,286,138,30,121,1);SendMessageW(ui->duration,EM_SETLIMITTEXT,4,0);
        ui->installation=add(L"STATIC",L"Installation: select a valid activation request",0,24,519,650,23,0,1);
        ui->hint=add(L"STATIC",L"",0,24,543,650,46,0,1);
        ui->status=add(L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL,24,592,650,62,400);
        ui->action=add(L"BUTTON",L"Issue / renew license",WS_TABSTOP|BS_DEFPUSHBUTTON,24,664,225,32,300);
        add(L"BUTTON",L"Check signing key",WS_TABSTOP,264,664,230,32,302,1);
        add(L"BUTTON",L"Close",WS_TABSTOP,564,664,110,32,301);
        layout(*ui);mode(*ui,1);return 0;}
    case WM_DPICHANGED:{ui->dpi=HIWORD(w);auto* r=reinterpret_cast<RECT*>(l);SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);layout(*ui);return 0;}
    case WM_SIZE:layout(*ui);return 0;
    case WM_VSCROLL:scroll(*ui,hwnd,SB_VERT,LOWORD(w));return 0;
    case WM_HSCROLL:scroll(*ui,hwnd,SB_HORZ,LOWORD(w));return 0;
    case WM_MOUSEWHEEL:ui->scrollY-=MulDiv(short(HIWORD(w)),60*ui->dpi,120*96);layout(*ui);return 0;
    case WM_CTLCOLORSTATIC:SetTextColor(reinterpret_cast<HDC>(w),RGB(66,30,93));SetBkColor(reinterpret_cast<HDC>(w),RGB(248,246,252));return reinterpret_cast<LRESULT>(ui->background);
    case WM_ERASEBKGND:{RECT r;GetClientRect(hwnd,&r);FillRect(reinterpret_cast<HDC>(w),&r,ui->background);return 1;}
    case WM_COMMAND:try{
        int id=LOWORD(w);if(id==301){SendMessageW(hwnd,WM_CLOSE,0,0);return 0;}if(ui->busy)return 0;
        if(HIWORD(w)==EN_SETFOCUS || HIWORD(w)==BN_SETFOCUS){
            RECT child{},area{};GetWindowRect(reinterpret_cast<HWND>(l),&child);MapWindowPoints(nullptr,hwnd,reinterpret_cast<POINT*>(&child),2);GetClientRect(hwnd,&area);
            if(child.top<0)ui->scrollY+=child.top;else if(child.bottom>area.bottom)ui->scrollY+=child.bottom-area.bottom;
            if(child.left<0)ui->scrollX+=child.left;else if(child.right>area.right)ui->scrollX+=child.right-area.right;layout(*ui);return 0;
        }
        if(id==303){EnableWindow(ui->action,IsDlgButtonChecked(hwnd,303)==BST_CHECKED);return 0;}
        if(id==10 || id==11){mode(*ui,id-10);return 0;}
        if(id==120 || (id==121 && HIWORD(w)==EN_CHANGE)){if(ui->hint)issueType(*ui);return 0;}
        if(id==200 || id==201){browse(hwnd,*ui,id-200);return 0;}
        if(id==210 || id==211 || id==215){browse(hwnd,*ui,id-210);return 0;}
        if(id==300){start(hwnd,*ui);return 0;}
        if(id==302){start(hwnd,*ui,true);return 0;}
    }catch(const std::exception& e){auto error=L"Failed: "+wide(e.what());SetWindowTextW(ui->status,error.c_str());MessageBoxW(hwnd,error.c_str(),L"Karizmi License Issuer",MB_OK|MB_ICONERROR);}break;
    case Finished:if(ui->worker.joinable())ui->worker.join();setBusy(*ui,false);SetWindowTextW(ui->status,ui->result.c_str());if(ui->success && ui->mode==0){
        if(ui->expectedKey.empty())SetWindowTextW(ui->issue[0],value(ui->keys[0]).c_str());
        else {CheckDlgButton(hwnd,303,BST_UNCHECKED);EnableWindow(ui->action,FALSE);}
    }return 0;
    case WM_CLOSE:if(ui->busy){SetWindowTextW(ui->status,L"Please wait for the current operation to finish before closing.");return 0;}DestroyWindow(hwnd);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }return DefWindowProcW(hwnd,message,w,l);
}
}
int runKeygenGui(std::optional<std::vector<uint8_t>> expectedKey){
    FreeConsole();SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Window ui;ui.expectedKey=expectedKey?std::move(*expectedKey):karizmi::compiledLicenseCurrentPublicKey();HINSTANCE instance=GetModuleHandleW(nullptr);WNDCLASSW c{};c.lpfnWndProc=procedure;c.hInstance=instance;c.lpszClassName=L"KarizmiSigningKeys";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_KARIZMI));RegisterClassW(&c);
    ui.dpi=GetDpiForSystem();RECT bounds{0,0,MulDiv(Width,ui.dpi,96),MulDiv(Height,ui.dpi,96)};auto style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_VSCROLL|WS_HSCROLL;AdjustWindowRectExForDpi(&bounds,style,FALSE,0,ui.dpi);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    HWND hwnd=CreateWindowW(c.lpszClassName,L"Karizmi License Issuer",style,work.left,work.top,std::min(bounds.right-bounds.left,work.right-work.left),std::min(bounds.bottom-bounds.top,work.bottom-work.top),nullptr,nullptr,instance,&ui);
    if(!hwnd)return 1;ShowWindow(hwnd,SW_SHOW);ShowWindow(hwnd,SW_SHOW);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(hwnd,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return 0;
}
