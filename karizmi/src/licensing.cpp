// SPDX-License-Identifier: GPL-3.0-or-later
#include "karizmi/licensing.h"
#include "license_public_key.h"
#include <botan/ed25519.h>
#include <botan/pubkey.h>
#include <botan/hex.h>
#include <botan/hash.h>
#include <windows.h>
#include <shlobj.h>
#include <sddl.h>
#include <aclapi.h>
#include <wincrypt.h>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace karizmi {
namespace {
constexpr uint32_t RequestMagic=0x4b4c5251,PayloadMagic=0x4b4c504c,EnvelopeMagic=0x4b4c5347,StoreMagic=0x4b4c5354;
InstanceId readId(Reader& r){auto bytes=r.bytes(16);InstanceId id{};std::copy(bytes.begin(),bytes.end(),id.begin());return id;}
void header(Reader& r,uint32_t magic){if(r.u32()!=magic || r.u16()!=1)throw std::runtime_error("Unsupported licensing file format");}
bool validOrganization(const std::string& s){return !s.empty() && s.size()<=128 && std::none_of(s.begin(),s.end(),[](unsigned char c){return c<32 || c==127;}) && MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0)>0;}
void validate(const License& l){
    if(!validOrganization(l.organization) || !l.issued || l.issued>=l.expires || l.starts>=l.expires || l.expires>253402214400ULL || l.students!=10)throw std::runtime_error("Invalid license fields");
    if(l.kind==LicenseKind::Standard && l.grace==LicenseGrace)return;
    if(l.kind==LicenseKind::Test && l.grace==0 && l.starts==l.issued && l.expires-l.issued>=60 && l.expires-l.issued<=86400 && (l.expires-l.issued)%60==0)return;
    throw std::runtime_error("Unsupported license kind, duration or grace period");
}
uint16_t versionHeader(Reader& r,uint32_t magic){if(r.u32()!=magic)throw std::runtime_error("Invalid licensing file format");auto version=r.u16();if(version!=1 && version!=2)throw std::runtime_error("Unsupported license version; update Teacher");return version;}
std::filesystem::path defaultDirectory(){wchar_t* path{};if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&path)))throw std::runtime_error("Cannot locate local application data");std::filesystem::path result=std::filesystem::path(path)/L"Karizmi"/L"Licensing";CoTaskMemFree(path);return result;}
void protectDirectory(const std::filesystem::path& path){
    std::filesystem::create_directories(path);
    if(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw std::runtime_error("Licensing directory must not be a reparse point");
    HANDLE token{};if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))throw std::runtime_error("Cannot query licensing owner");
    DWORD size=0;GetTokenInformation(token,TokenUser,nullptr,0,&size);std::vector<uint8_t> info(size);
    bool ok=GetTokenInformation(token,TokenUser,info.data(),size,&size)!=FALSE;CloseHandle(token);if(!ok)throw std::runtime_error("Cannot query licensing owner");
    wchar_t* sid{};if(!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(info.data())->User.Sid,&sid))throw std::runtime_error("Cannot identify licensing owner");
    std::wstring sddl=L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FA;;;"+std::wstring(sid)+L")";LocalFree(sid);
    PSECURITY_DESCRIPTOR descriptor{};if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),SDDL_REVISION_1,&descriptor,nullptr))throw std::runtime_error("Cannot create licensing ACL");
    PACL dacl{};BOOL present{},def{};GetSecurityDescriptorDacl(descriptor,&present,&dacl,&def);
    auto result=SetNamedSecurityInfoW(const_cast<wchar_t*>(path.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|PROTECTED_DACL_SECURITY_INFORMATION,nullptr,nullptr,dacl,nullptr);LocalFree(descriptor);
    if(result!=ERROR_SUCCESS)throw std::runtime_error("Cannot protect licensing directory");
}
}
LicenseTime licenseUtc(){return uint64_t(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());}
std::string licenseDate(LicenseTime t){std::time_t time=std::time_t(t);std::tm value{};if(gmtime_s(&value,&time))return "Invalid UTC date";std::ostringstream out;out<<std::put_time(&value,"%Y-%m-%d %H:%M:%S UTC");return out.str();}
LicenseTime parseLicenseDate(const std::string& s){if(s.size()!=10 || s[4]!='-' || s[7]!='-')throw std::runtime_error("Date must be YYYY-MM-DD");std::tm t{};std::istringstream in(s);in>>std::get_time(&t,"%Y-%m-%d");if(in.fail())throw std::runtime_error("Invalid UTC date");auto seconds=_mkgmtime64(&t);if(seconds<0 || licenseDate(uint64_t(seconds)).substr(0,10)!=s)throw std::runtime_error("Invalid UTC calendar date");return uint64_t(seconds);}
std::vector<uint8_t> readLicenseFile(const std::filesystem::path& path,size_t maximum){std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)throw std::runtime_error("Cannot open licensing file");auto size=in.tellg();if(size<0 || uint64_t(size)>maximum)throw std::runtime_error("Licensing file exceeds size limit");std::vector<uint8_t> bytes(size_t(size),uint8_t{});in.seekg(0);if(!bytes.empty() && !in.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))throw std::runtime_error("Cannot read licensing file");return bytes;}
void writeLicenseFile(const std::filesystem::path& path,std::span<const uint8_t> bytes,bool replace){
    InstanceId random{};randomBytes(random);auto temp=path;
    auto suffix=installationText(random);temp=path;temp+=std::wstring(L".")+std::wstring(suffix.begin(),suffix.end())+L".tmp";
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create licensing output");
    DWORD wrote{};bool ok=WriteFile(file,bytes.data(),DWORD(bytes.size()),&wrote,nullptr) && wrote==bytes.size() && FlushFileBuffers(file);CloseHandle(file);
    if(!ok || !MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0))){DeleteFileW(temp.c_str());throw std::runtime_error("Cannot save licensing output; destination may already exist");}
}
std::string installationText(const InstanceId& id){return Botan::hex_encode(id);}
std::vector<uint8_t> activationRequest(const InstanceId& id){Writer w;w.u32(RequestMagic);w.u16(1);w.bytes(id);return w.data;}
InstanceId parseActivationRequest(std::span<const uint8_t> bytes){Reader r(bytes);header(r,RequestMagic);auto id=readId(r);r.end();return id;}
std::vector<uint8_t> licensePayload(const License& l){validate(l);Writer w;w.u32(PayloadMagic);w.u16(2);w.bytes(l.id);w.bytes(l.installation);w.text(l.organization);w.u64(l.issued);w.u64(l.starts);w.u64(l.expires);w.u32(uint32_t(l.grace));w.u16(l.students);w.u16(uint16_t(l.kind));return w.data;}
std::vector<uint8_t> licenseEnvelope(std::span<const uint8_t> payload,std::span<const uint8_t> signature){if(payload.size()>1024 || signature.size()!=64)throw std::runtime_error("Invalid license envelope");Reader p(payload);auto version=versionHeader(p,PayloadMagic);Writer w;w.u32(EnvelopeMagic);w.u16(version);w.u32(uint32_t(payload.size()));w.bytes(payload);w.bytes(signature);return w.data;}
License verifyLicense(std::span<const uint8_t> envelope,std::span<const uint8_t> key){
    return verifyTrustedLicense(envelope,{std::vector<uint8_t>(key.begin(),key.end())});
}
std::vector<uint8_t> compiledLicenseCurrentPublicKey(){
    return std::string(KarizmiLicensePublicKeyHex).empty()?std::vector<uint8_t>{}:Botan::hex_decode(KarizmiLicensePublicKeyHex);
}
std::string licenseKeyFingerprint(std::span<const uint8_t> key){
    if(key.size()!=32)throw std::runtime_error("Invalid verification key");
    auto hash=Botan::HashFunction::create_or_throw("SHA-256");hash->update(key);
    return Botan::hex_encode(hash->final()).substr(0,16);
}
License verifyTrustedLicense(std::span<const uint8_t> envelope,const std::vector<std::vector<uint8_t>>& keys){
    if(keys.empty() || keys.size()>2 || std::any_of(keys.begin(),keys.end(),[](const auto& key){return key.size()!=32;}))throw std::runtime_error("Licensing verification key is not configured; use a publisher-configured Teacher build");
    if(envelope.size()>2048)throw std::runtime_error("License file is oversized");Reader r(envelope);auto version=versionHeader(r,EnvelopeMagic);auto size=r.u32();if(size>1024)throw std::runtime_error("Oversized license payload");auto payload=r.bytes(size),sig=r.bytes(64);r.end();
    bool verified=false;for(const auto& key:keys){Botan::Ed25519_PublicKey publicKey(key);Botan::PK_Verifier verifier(publicKey,"Pure");if(verifier.verify_message(payload,sig)){verified=true;break;}}
    if(!verified){std::string ids;for(const auto& key:keys){if(!ids.empty())ids+=", ";ids+=licenseKeyFingerprint(key);}
        throw std::runtime_error("License signature does not match this Teacher build (or the file was altered). Trusted key IDs: "+ids+". Compare these with Check signing key in the matching issuer. Importing cannot change trusted keys.");}
    Reader p(payload);if(versionHeader(p,PayloadMagic)!=version)throw std::runtime_error("License envelope/payload versions differ");License l;l.id=readId(p);l.installation=readId(p);l.organization=p.text();l.issued=p.u64();l.starts=p.u64();l.expires=p.u64();l.grace=p.u32();l.students=p.u16();if(version==2)l.kind=LicenseKind(p.u16());else if(l.grace!=LicenseGrace)throw std::runtime_error("Unsupported legacy grace period");p.end();validate(l);return l;
}
LicenseManager::LicenseManager(std::filesystem::path directory,std::vector<uint8_t> key,LicenseClock clock,std::vector<uint8_t> previousKey):directory_(std::move(directory)),clock_(std::move(clock)){
    try {
        if(!clock_.utc)clock_.utc=licenseUtc;if(!clock_.monotonic)clock_.monotonic=[]{return GetTickCount64();};
        // Explicit test keys replace embedded trust entirely; production builds
        // contain a fixed current/previous pair. License files never add trust.
        if(key.empty()){
            if(std::string(KarizmiLicensePublicKeyHex).size()==64)key=Botan::hex_decode(KarizmiLicensePublicKeyHex);
            if(previousKey.empty() && std::string(KarizmiLicensePreviousPublicKeyHex).size()==64)previousKey=Botan::hex_decode(KarizmiLicensePreviousPublicKeyHex);
        }
        if(!key.empty()){if(key.size()!=32)throw std::runtime_error("Invalid licensing public key");publicKeys_.push_back(std::move(key));}
        if(!previousKey.empty()){
            if(previousKey.size()!=32 || publicKeys_.empty())throw std::runtime_error("Invalid previous licensing public key");
            if(previousKey!=publicKeys_.front())publicKeys_.push_back(std::move(previousKey));
        }
        if(directory_.empty())directory_=defaultDirectory();protectDirectory(directory_);auto file=directory_/L"state.bin";
        if(std::filesystem::exists(file)){
            if(GetFileAttributesW(file.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw std::runtime_error("Licensing state must not be a reparse point");
            auto encrypted=readLicenseFile(file,16384);DATA_BLOB source{DWORD(encrypted.size()),encrypted.data()},plain{};
            if(!CryptUnprotectData(&source,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain))throw std::runtime_error("Licensing state is corrupt or belongs to another Windows user");
            try {Reader r({plain.pbData,plain.cbData});if(r.u32()!=StoreMagic)throw std::runtime_error("Invalid licensing state");auto version=r.u16();if(version!=1 && version!=2)throw std::runtime_error("Unsupported licensing state version");installation_=readId(r);lastUtc_=r.u64();latestIssued_=r.u64();trialStarted_=version==2?r.u64():lastUtc_;auto size=r.u32();if(size>2048)throw std::runtime_error("Invalid licensing state");envelope_=r.bytes(size);r.end();}
            catch(...){SecureZeroMemory(plain.pbData,plain.cbData);LocalFree(plain.pbData);throw;}
            SecureZeroMemory(plain.pbData,plain.cbData);LocalFree(plain.pbData);
            if(lastUtc_>253402300799ULL || !trialStarted_ || trialStarted_>lastUtc_ || (envelope_.empty() && latestIssued_))throw std::runtime_error("Invalid licensing watermark");
            if(!envelope_.empty()){
                if(!latestIssued_) throw std::runtime_error("Missing issuance watermark");
                // Retiring a verification key can invalidate the signed license without
                // invalidating the protected installation. Never fall back to trial.
                try { license_=verifyTrustedLicense(envelope_,publicKeys_); }
                catch(const std::runtime_error& e) { storedLicenseError_=e.what(); }
                if(license_ && (license_->installation!=installation_ || license_->issued!=latestIssued_))
                    throw std::runtime_error("Inconsistent licensing state");
            }
            if(storedLicenseError_.empty()) persist();
        }else {randomBytes(installation_);lastUtc_=clock_.utc();trialStarted_=lastUtc_;persist();}
        baseUtc_=std::max(lastUtc_,clock_.utc());baseMono_=clock_.monotonic();lastSaved_=lastUtc_;
    }catch(const std::exception& e){error_=e.what();}
}
void LicenseManager::persist(){Writer w;w.u32(StoreMagic);w.u16(2);w.bytes(installation_);w.u64(lastUtc_);w.u64(latestIssued_);w.u64(trialStarted_);w.u32(uint32_t(envelope_.size()));w.bytes(envelope_);DATA_BLOB source{DWORD(w.data.size()),w.data.data()},encrypted{};
    if(!CryptProtectData(&source,L"Karizmi offline license state",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted))throw std::runtime_error("Cannot protect licensing state");erase(w.data);
    try {writeLicenseFile(directory_/L"state.bin",{encrypted.pbData,encrypted.cbData},true);}catch(...){LocalFree(encrypted.pbData);throw;}LocalFree(encrypted.pbData);
}
LicenseStatus LicenseManager::evaluate(){LicenseStatus s;s.installation=installation_;s.license=license_;s.configured=!publicKeys_.empty();for(const auto& key:publicKeys_)s.verificationKeyIds.push_back(licenseKeyFingerprint(key));if(!error_.empty()){s.message="Licensing unavailable: "+error_;return s;}
    auto wall=clock_.utc(),mono=clock_.monotonic();auto elapsed=mono>=baseMono_?(mono-baseMono_)/1000:0;auto monotonicTime=baseUtc_+elapsed;auto effective=std::max({wall,lastUtc_,monotonicTime});
    s.effectiveUtc=effective;s.clockWarning=wall+ClockTolerance<effective;lastUtc_=effective;
    // Retain fractional elapsed time across frequent checks. Reset the baseline
    // only when a forward wall-clock observation overtakes monotonic time.
    if(effective>monotonicTime){baseUtc_=effective;baseMono_=mono;}
    if(effective>=lastSaved_+60){try{persist();lastSaved_=effective;}catch(const std::exception& e){error_=e.what();s.message="Licensing state cannot be saved; new sessions are blocked";return s;}}
    s.trialEnds=trialStarted_+TeacherTrial;
    if(s.clockWarning){s.phase=LicensePhase::ClockWarning;s.message="Clock verification required: correct Windows date/time before starting new sessions.";}
    else if(!storedLicenseError_.empty()){
        s.message="Stored license rejected. "+storedLicenseError_+" Export a request and import a newer signed renewal.";
    }
    else if(!license_ && effective<s.trialEnds){s.phase=LicensePhase::TrialActive;s.trialActive=true;s.newSessions=true;s.message="Three-day free trial active until "+licenseDate(s.trialEnds)+". A signed license is required afterward.";if(!s.configured)s.message+=" Publisher must configure a verification key before issuing a renewal build.";}
    else if(!s.configured)s.message="Trial ended or activation unavailable. A signed license and a publisher-configured verification key are required for new exams.";
    else if(!license_){s.phase=LicensePhase::TrialExpired;s.message="Three-day free trial ended. Import a signed license to start a new exam.";}
    else if(effective<license_->starts){s.phase=LicensePhase::Future;s.message="License is not valid yet.";}
    else if(effective>=license_->expires+license_->grace){s.phase=LicensePhase::Expired;s.message=license_->kind==LicenseKind::Test?"Test license expired (no grace). Import a renewal to start a new exam.":"License expired after its seven-day grace period. Import a renewal to start a new exam.";}
    else {s.newSessions=true;s.phase=effective>=license_->expires?LicensePhase::Grace:LicensePhase::Active;s.message=s.phase==LicensePhase::Grace?"Grace period: renew before "+licenseDate(license_->expires+license_->grace):"License active until "+licenseDate(license_->expires);}
    return s;
}
LicenseStatus LicenseManager::status(){std::lock_guard lock(mutex_);return evaluate();}
std::string licenseStatusLabel(const LicenseStatus& s){
    switch(s.phase){
    case LicensePhase::TrialActive:return "Trial: Active";
    case LicensePhase::TrialExpired:return "Trial: Expired";
    case LicensePhase::Active:return s.license && s.license->kind==LicenseKind::Test?"Test: Active":"License: Active";
    case LicensePhase::Grace:return "License: Grace";
    case LicensePhase::Expired:return "License: Expired";
    case LicensePhase::Future:return "License: Pending";
    case LicensePhase::ClockWarning:return "License: Check clock";
    default:return "License: Unavailable";
    }
}
std::string licenseRemaining(const LicenseStatus& s){
    LicenseTime deadline=0;std::string prefix;
    switch(s.phase){
    case LicensePhase::TrialActive:deadline=s.trialEnds;prefix="Trial ends in ";break;
    case LicensePhase::Active:if(s.license)deadline=s.license->expires;prefix="Expires in ";break;
    case LicensePhase::Grace:if(s.license)deadline=s.license->expires+s.license->grace;prefix="License expired - grace ends in ";break;
    case LicensePhase::Future:if(s.license)deadline=s.license->starts;prefix="Valid in ";break;
    case LicensePhase::Expired:case LicensePhase::TrialExpired:return "Expired - renewal required";
    default:return s.message;
    }
    auto remaining=deadline>s.effectiveUtc?deadline-s.effectiveUtc:0;
    if(!remaining)return "Expiry reached - checking status";
    auto days=remaining/86400,hours=(remaining%86400)/3600,minutes=(remaining%3600)/60,seconds=remaining%60;
    if(remaining<3600)return prefix+std::to_string(minutes)+" min "+std::to_string(seconds)+" sec";
    return prefix+std::to_string(days)+" days, "+std::to_string(hours)+" hr, "+std::to_string(minutes)+" min";
}
void LicenseManager::tick(){status();}
void LicenseManager::exportRequest(const std::filesystem::path& file){std::lock_guard lock(mutex_);if(!error_.empty())throw std::runtime_error(error_);auto bytes=activationRequest(installation_);writeLicenseFile(file,bytes,true);}
void LicenseManager::importFile(const std::filesystem::path& file){auto bytes=readLicenseFile(file,2048);std::lock_guard lock(mutex_);if(!error_.empty())throw std::runtime_error(error_);auto l=verifyTrustedLicense(bytes,publicKeys_);if(l.installation!=installation_)throw std::runtime_error("License belongs to a different Teacher installation");auto s=evaluate();if(!error_.empty())throw std::runtime_error(error_);
    if(l.issued>lastUtc_+ClockTolerance || l.expires+l.grace<=lastUtc_)throw std::runtime_error("License is expired or has a future issue timestamp");
    if(l.issued<latestIssued_ || (l.issued==latestIssued_ && bytes!=envelope_))throw std::runtime_error("Older or conflicting renewal rejected");
    auto old=envelope_;auto oldLicense=license_;auto oldIssued=latestIssued_;envelope_=bytes;license_=l;latestIssued_=l.issued;
    try{persist();storedLicenseError_.clear();}catch(...){envelope_=std::move(old);license_=oldLicense;latestIssued_=oldIssued;throw;}
}
void LicenseManager::requireNew(){std::lock_guard lock(mutex_);auto s=evaluate();if(!s.newSessions)throw std::runtime_error(s.message);}
bool LicenseManager::admit(const InstanceId& id){std::lock_guard lock(mutex_);if(admitted_.count(id))return true;if(!evaluate().newSessions || admitted_.size()>=10)return false;admitted_.insert(id);return true;}
void LicenseManager::revoke(const InstanceId& id){std::lock_guard lock(mutex_);admitted_.erase(id);}
void LicenseManager::endExam(){std::lock_guard lock(mutex_);admitted_.clear();}
}
