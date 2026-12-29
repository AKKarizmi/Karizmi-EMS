// SPDX-License-Identifier: GPL-3.0-or-later
#include "signing_keys.h"
#include "license_issue.h"
#include "issuer_gui.h"
#include <botan/ed25519.h>
#include <botan/auto_rng.h>
#include <botan/pubkey.h>
#include <botan/pkcs8.h>
#include <botan/secmem.h>
#include <windows.h>
#include <conio.h>
#include <iostream>
using namespace karizmi;
namespace {
Botan::secure_vector<uint8_t> password(const char* prompt){
    DWORD mode{};if(!GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode))throw std::runtime_error("Use an interactive console; passwords are not accepted as arguments or redirected input");
    std::cerr<<prompt;Botan::secure_vector<uint8_t> pass;
    for(;;){int c=_getch();if(c==13)break;if(c==3 || c==27)throw std::runtime_error("Cancelled");if(c==8){if(!pass.empty())pass.pop_back();continue;}if(c==0 || c==224){_getch();continue;}if(c>=32 && c<127 && pass.size()<256)pass.push_back(uint8_t(c));}
    std::cerr<<"\n";if(pass.size()<12)throw std::runtime_error("Use a passphrase of at least 12 printable ASCII characters");return pass;
}
std::string utf8(const wchar_t* s){int size=WideCharToMultiByte(CP_UTF8,0,s,-1,nullptr,0,nullptr,nullptr);std::string result(size,0);WideCharToMultiByte(CP_UTF8,0,s,-1,result.data(),size,nullptr,nullptr);result.pop_back();return result;}
}
int wmain(int argc,wchar_t** argv)try {
    if(argc==1 || (argc==2 && std::wstring(argv[1])==L"gui"))return runKeygenGui();
    if(argc==4 && std::wstring(argv[1])==L"keygen"){
        auto pass = password("New signing-key passphrase: ");
        auto confirm = password("Confirm passphrase: ");
        auto id=generateSigningKeys(argv[2], argv[3], pass, confirm);
        std::cout<<"Created key ID "<<id<<". Keep the encrypted private file offline. Build both Teacher and issuer with the new public .hex before using it. Existing builds keep their keys.\n";return 0;
    }
    if(argc==3 && std::wstring(argv[1])==L"check-key"){
        auto pass=password("Signing-key passphrase: ");auto key=checkedSigningKey(argv[2],pass,compiledLicenseCurrentPublicKey());
        std::cout<<"Signing key ID: "<<licenseKeyFingerprint(key->raw_public_key_bits())<<". Check succeeded; no license written.\n";return 0;
    }
    if((argc==7 || argc==8) && std::wstring(argv[1])==L"issue"){
        auto pass=password("Signing-key passphrase: ");
        auto l=issueLicense(argv[2],argv[3],utf8(argv[4]),utf8(argv[5]),argv[6],pass,argc==8?utf8(argv[7]):"");
        std::cout<<"Signed license issued. Valid until "<<licenseDate(l.expires)<<" (exclusive); grace until "<<licenseDate(l.expires+LicenseGrace)<<".\n";return 0;
    }
    if(argc==7 && std::wstring(argv[1])==L"issue-test"){
        auto minutes=testLicenseMinutes(utf8(argv[5]));auto pass=password("Signing-key passphrase: ");
        auto l=issueLicense(argv[2],argv[3],utf8(argv[4]),"",argv[6],pass,"",minutes);
        std::cout<<"Signed TEST license issued. Expires "<<licenseDate(l.expires)<<". No grace period. Timer starts at issuance.\n";return 0;
    }
    std::cerr<<"Offline issuer (owner only; never ship with Teacher/Student)\n"
        "  KarizmiLicenseIssuer keygen private.pem public.hex\n"
        "  KarizmiLicenseIssuer check-key private.pem\n"
        "  KarizmiLicenseIssuer issue private.pem activation.kreq \"Organization\" YYYY-MM-DD output.klic [start-YYYY-MM-DD]\n"
        "  KarizmiLicenseIssuer issue-test private.pem activation.kreq \"Organization\" minutes output.klic\n"
        "Expiry argument is the last licensed UTC calendar day. Payment is verified manually by the issuer.\n";return 2;
}catch(const std::exception& e){std::cerr<<"Issuer error: "<<e.what()<<"\n";return 1;}
