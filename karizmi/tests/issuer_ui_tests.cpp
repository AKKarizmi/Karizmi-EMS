// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise the real owner GUI with disposable keys, never the publisher's key.
#include "../tools/keygen_gui.cpp"
#include <botan/hex.h>
#include <iostream>

int main(){
    karizmi::InstanceId id{};karizmi::randomBytes(id);
    auto folder=std::filesystem::temp_directory_path()/("Karizmi-Issuer-Test-"+karizmi::installationText(id));
    std::filesystem::create_directory(folder);
    auto privateKey=folder/L"test.pem",publicKey=folder/L"test.hex",request=folder/L"test.kreq",output=folder/L"test.klic",renewal=folder/L"renewal.klic",shortFile=folder/L"short.klic";
    karizmi::writeLicenseFile(request,karizmi::activationRequest(id));
    std::string failure;
    std::thread driver([&]{HWND hwnd{};
        try{
            auto until=GetTickCount64()+10000;
            while(!hwnd && GetTickCount64()<until){
                EnumWindows([](HWND window,LPARAM context)->BOOL{
                    DWORD process{};GetWindowThreadProcessId(window,&process);
                    wchar_t type[64]{};GetClassNameW(window,type,64);
                    if(process==GetCurrentProcessId() && wcscmp(type,L"KarizmiSigningKeys")==0){*reinterpret_cast<HWND*>(context)=window;return FALSE;}
                    return TRUE;
                },reinterpret_cast<LPARAM>(&hwnd));Sleep(20);
            }
            if(!hwnd)throw std::runtime_error("Issuer window missing");
            wchar_t date[64]{};SendMessageW(GetDlgItem(hwnd,113),WM_GETTEXT,64,reinterpret_cast<LPARAM>(date));
            if(wcslen(date)!=10)throw std::runtime_error("Default start date is not YYYY-MM-DD");
            karizmi::parseLicenseDate(utf8(date));
            auto put=[&](int field,const std::wstring& text){SendMessageW(GetDlgItem(hwnd,field),WM_SETTEXT,0,reinterpret_cast<LPARAM>(text.c_str()));};
            auto click=[&](int command){SendMessageW(hwnd,WM_COMMAND,MAKEWPARAM(command,BN_CLICKED),0);};
            // Exercise both panels at 100%, 125%, 150%, and 200%.
            for(int dpi:{96,120,144,192}){
                // A synthetic DPI message does not change Windows' actual
                // nonclient DPI. Preserve the real frame while scaling content.
                RECT outer{},client{};GetWindowRect(hwnd,&outer);GetClientRect(hwnd,&client);
                RECT bounds{0,0,MulDiv(Width,dpi,96)+(outer.right-outer.left-client.right),MulDiv(Height,dpi,96)+(outer.bottom-outer.top-client.bottom)};
                OffsetRect(&bounds,20,20);
                SendMessageW(hwnd,WM_DPICHANGED,MAKEWPARAM(dpi,dpi),reinterpret_cast<LPARAM>(&bounds));
                for(int panel:{10,11}){
                    click(panel);bool valid=true;
                    EnumChildWindows(hwnd,[](HWND child,LPARAM context)->BOOL{
                        if(!IsWindowVisible(child))return TRUE;
                        RECT rectangle{},client{};auto parent=GetParent(child);GetClientRect(parent,&client);GetWindowRect(child,&rectangle);MapWindowPoints(nullptr,parent,reinterpret_cast<POINT*>(&rectangle),2);
                        SCROLLINFO x{sizeof(x),SIF_ALL},y{sizeof(y),SIF_ALL};GetScrollInfo(parent,SB_HORZ,&x);GetScrollInfo(parent,SB_VERT,&y);
                        OffsetRect(&rectangle,x.nPos,y.nPos);client.right=std::max<LONG>(client.right,x.nMax+1);client.bottom=std::max<LONG>(client.bottom,y.nMax+1);
                        if(rectangle.left<0 || rectangle.top<0 || rectangle.right>client.right || rectangle.bottom>client.bottom || rectangle.right<=rectangle.left || rectangle.bottom<=rectangle.top){std::cerr<<"Issuer control "<<GetDlgCtrlID(child)<<" bounds "<<rectangle.left<<","<<rectangle.top<<","<<rectangle.right<<","<<rectangle.bottom<<" client "<<client.right<<","<<client.bottom<<"\n";*reinterpret_cast<bool*>(context)=false;}
                        return TRUE;
                    },reinterpret_cast<LPARAM>(&valid));
                    if(!valid)throw std::runtime_error("Issuer control outside the client area at tested DPI");
                    SendMessageW(hwnd,WM_HSCROLL,SB_RIGHT,0);SendMessageW(hwnd,WM_VSCROLL,SB_BOTTOM,0);
                    RECT action{},area{};GetWindowRect(GetDlgItem(hwnd,301),&action);MapWindowPoints(nullptr,hwnd,reinterpret_cast<POINT*>(&action),2);GetClientRect(hwnd,&area);
                    if(action.left<0 || action.top<0 || action.right>area.right || action.bottom>area.bottom)throw std::runtime_error("Cannot scroll to issuer Close button");
                    SendMessageW(hwnd,WM_HSCROLL,SB_LEFT,0);SendMessageW(hwnd,WM_VSCROLL,SB_TOP,0);
                }
            }
            auto wait=[&](const wchar_t* expected){auto deadline=GetTickCount64()+30000;wchar_t text[4096]{};
                do{SendMessageW(GetDlgItem(hwnd,400),WM_GETTEXT,4096,reinterpret_cast<LPARAM>(text));if(std::wstring(text).find(expected)!=std::wstring::npos)return;Sleep(30);}while(GetTickCount64()<deadline);
                throw std::runtime_error("Expected issuer result was not displayed");};
            click(10);put(100,privateKey.wstring());put(101,publicKey.wstring());put(102,L"Disposable-test-passphrase-42");put(103,L"Disposable-test-passphrase-42");click(300);wait(L"Keys created.");
            if(!std::filesystem::exists(privateKey) || !std::filesystem::exists(publicKey))throw std::runtime_error("GUI key generation failed");
            wait(L"Build Teacher and issuer together");
            click(11);put(111,request.wstring());put(112,L"GUI Test School");put(113,L"2026-01-01");put(114,L"2030-06-30");put(115,output.wstring());put(116,L"Wrong-test-passphrase-42");click(300);wait(L"Failed:");
            if(std::filesystem::exists(output))throw std::runtime_error("Wrong passphrase created a license");
            put(116,L"Disposable-test-passphrase-42");click(300);wait(L"License saved:");
            auto bytes=karizmi::readLicenseFile(publicKey,64);auto pub=Botan::hex_decode(std::string(bytes.begin(),bytes.end()));
            put(116,L"Disposable-test-passphrase-42");click(302);wait(L"Signing key verified.");
            std::string passText="Disposable-test-passphrase-42";std::span<const uint8_t> pass(reinterpret_cast<const uint8_t*>(passText.data()),passText.size());
            auto wrongKey=pub;wrongKey[0]^=1;
            bool mismatch=false;try{karizmi::issueLicense(privateKey,request,"Mismatch test","",shortFile,pass,"",5,wrongKey);}catch(const std::exception& e){mismatch=std::string(e.what()).find("Signing key mismatch")!=std::string::npos;}
            if(!mismatch || std::filesystem::exists(shortFile))throw std::runtime_error("Mismatched issuer build wrote a license");
            bool samePath=false;
            try{karizmi::generateSigningKeys(shortFile,shortFile,pass,pass);}catch(const std::exception&){samePath=true;}
            if(!samePath || std::filesystem::exists(shortFile))throw std::runtime_error("Identical key paths wrote a file");
            auto matching=karizmi::issueLicense(privateKey,request,"Matching test","",shortFile,pass,"",5,pub);
            if(karizmi::verifyLicense(karizmi::readLicenseFile(shortFile),pub).id!=matching.id)throw std::runtime_error("Matching signing key failed");std::filesystem::remove(shortFile);
            auto license=karizmi::verifyLicense(karizmi::readLicenseFile(output),pub);
            if(license.installation!=id || license.organization!="GUI Test School" || license.expires!=karizmi::parseLicenseDate("2030-07-01"))throw std::runtime_error("GUI license payload mismatch");
            put(114,L"2031-06-30");put(115,renewal.wstring());put(116,L"Disposable-test-passphrase-42");click(300);wait(L"License saved:");
            auto renewed=karizmi::verifyLicense(karizmi::readLicenseFile(renewal),pub);if(renewed.expires<=license.expires)throw std::runtime_error("Renewal expiry did not advance");
            // Repeating issuance must preserve an existing output.
            auto saved=karizmi::readLicenseFile(renewal);put(116,L"Disposable-test-passphrase-42");click(300);wait(L"Failed:");if(karizmi::readLicenseFile(renewal)!=saved)throw std::runtime_error("Existing license was overwritten");
            for(auto invalid:{"0","1441","-1","1.5","","abc"}){bool rejected=false;try{karizmi::testLicenseMinutes(invalid);}catch(...){rejected=true;}if(!rejected)throw std::runtime_error("Invalid duration accepted");}
            SendMessageW(GetDlgItem(hwnd,120),BM_SETCHECK,BST_CHECKED,0);click(120);
            if(IsWindowEnabled(GetDlgItem(hwnd,113)) || IsWindowEnabled(GetDlgItem(hwnd,114)) || !IsWindowEnabled(GetDlgItem(hwnd,121)))throw std::runtime_error("Test duration controls not enabled correctly");
            for(unsigned minutes:{30u,1u}){
                put(121,std::to_wstring(minutes));put(115,shortFile.wstring());put(116,L"Disposable-test-passphrase-42");click(300);wait(L"TEST - no grace.");
                auto testLicense=karizmi::verifyLicense(karizmi::readLicenseFile(shortFile),pub);
                if(testLicense.kind!=karizmi::LicenseKind::Test || testLicense.grace!=0 || testLicense.starts!=testLicense.issued || testLicense.expires-testLicense.issued!=minutes*60)throw std::runtime_error("GUI test duration/signature incorrect");
                std::filesystem::remove(shortFile);
            }
            SendMessageW(hwnd,WM_CLOSE,0,0);
        }catch(const std::exception& e){failure=e.what();if(hwnd)PostMessageW(hwnd,WM_CLOSE,0,0);}
    });
    int result=runKeygenGui(std::vector<uint8_t>{});driver.join();
    for(auto path:{privateKey,publicKey,request,output,renewal,shortFile})std::filesystem::remove(path);
    std::filesystem::remove(folder);
    if(!failure.empty()){std::cerr<<failure<<"\n";return 1;}
    std::cout<<"GUI key generation, wrong password, signed issuance, renewal and overwrite protection passed.\n";return result;
}
