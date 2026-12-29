// SPDX-License-Identifier: GPL-3.0-or-later
#include "karizmi/licensing.h"
#include "karizmi/runtime.h"
#include <botan/ed25519.h>
#include <botan/auto_rng.h>
#include <botan/pubkey.h>
#include <botan/pkcs8.h>
#include <windows.h>
#include <wincrypt.h>
#include <iostream>
using namespace karizmi;
#define CHECK(x) do{if(!(x))throw std::runtime_error("Failed: " #x);}while(0)
template<class F> void rejects(F function){bool rejected=false;try{function();}catch(...){rejected=true;}CHECK(rejected);}
namespace karizmi {
struct RuntimeRecoveryTest {
    static void admission(std::shared_ptr<LicenseManager> manager){
        struct EngineStub:Engine {bool inputAvailable()const override{return true;}void attach(std::shared_ptr<SecureConnection>,const std::string&)override{throw std::runtime_error("Unlicensed runtime must not attach");}void detach()override{}void control(bool)override{}void releaseInput()override{}}engine;
        Runtime runtime(Role::Teacher,engine,{},manager);
        rejects([&]{runtime.connectTeacher("12345678");});CHECK(runtime.display().session.state==State::Ready);
        Approval approval;approval.role=Role::Teacher;randomBytes(approval.local);randomBytes(approval.peer);randomBytes(approval.current);approval.label="Approved test student";approval.address="192.0.2.8";
        runtime.firewallReady_=true;runtime.restoreApproval(approval);
        const auto deadline=GetTickCount64()+3000;bool blocked=false;
        while(GetTickCount64()<deadline){if(runtime.display().status.starts_with("License required")){blocked=true;break;}Sleep(10);}
        runtime.shutdown();CHECK(blocked && !runtime.current_);CHECK(runtime.display().session.state==State::Recovering);
    }
};
}
int main()try{
    Botan::AutoSeeded_RNG rng;Botan::Ed25519_PrivateKey key(rng),wrong(rng);
    auto pem=Botan::PKCS8::PEM_encode_encrypted_pbkdf_iter(key,rng,"Test-only-password-not-a-production-key",10000,"AES-256/CBC","SHA-256");
    CHECK(pem.find("ENCRYPTED PRIVATE KEY")!=std::string::npos);
    std::span<const uint8_t> encoded(reinterpret_cast<const uint8_t*>(pem.data()),pem.size());
    auto loaded=Botan::PKCS8::load_key(encoded,"Test-only-password-not-a-production-key");CHECK(loaded->public_key_bits()==key.public_key_bits());
    rejects([&]{Botan::PKCS8::load_key(encoded,"incorrect");});
    InstanceId random{};randomBytes(random);auto directory=std::filesystem::temp_directory_path()/("Karizmi-License-Test-"+installationText(random));
    auto request=directory/L"activation.kreq",file=directory/L"license.klic",invalid=directory/L"bad.klic";
    LicenseTime utc=parseLicenseDate("2026-11-11")+3600;Tick mono=1000;
    LicenseClock clock{[&]{return utc;},[&]{return mono;}};auto publicKey=key.raw_public_key_bits();
    {
        auto trialDirectory=directory/L"trial";auto initial=utc;InstanceId peer{};randomBytes(peer);LicenseTime deadline{};InstanceId installation{};
        {
            LicenseManager trial(trialDirectory,{},clock);auto status=trial.status();
            CHECK(status.trialActive && status.newSessions);deadline=status.trialEnds;installation=status.installation;CHECK(deadline==initial+TeacherTrial);CHECK(trial.admit(peer));
            {LicenseManager reopened(trialDirectory,{},clock);CHECK(reopened.status().trialEnds==deadline && reopened.status().installation==installation);}
            utc=deadline-1;CHECK(trial.status().newSessions);utc=deadline;CHECK(!trial.status().newSessions && !trial.status().trialActive);CHECK(trial.admit(peer));
            InstanceId fresh{};randomBytes(fresh);CHECK(!trial.admit(fresh));trial.endExam();CHECK(!trial.admit(peer));
        }
        {LicenseManager reopened(trialDirectory,{},clock);CHECK(!reopened.status().newSessions && reopened.status().trialEnds==deadline);utc-=3600;CHECK(reopened.status().clockWarning && !reopened.status().newSessions);}
        std::filesystem::remove(trialDirectory/L"state.bin");std::filesystem::remove(trialDirectory);utc=initial;mono=1000;
    }
    {
        auto migratedDirectory=directory/L"migration";InstanceId id{};
        {LicenseManager manager(migratedDirectory,{},clock);id=manager.status().installation;}
        // Old v1 stores lacked a first-launch field. Preserve their recorded UTC
        // once as the migration anchor, rather than granting a new trial each run.
        Writer old;old.u32(0x4b4c5354);old.u16(1);old.bytes(id);old.u64(utc-TeacherTrial-1);old.u64(0);old.u32(0);
        DATA_BLOB source{DWORD(old.data.size()),old.data.data()},encrypted{};CHECK(CryptProtectData(&source,L"test migration",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted));
        writeLicenseFile(migratedDirectory/L"state.bin",{encrypted.pbData,encrypted.cbData},true);LocalFree(encrypted.pbData);
        {LicenseManager manager(migratedDirectory,{},clock);CHECK(!manager.status().newSessions && manager.status().trialEnds==utc-1 && manager.status().installation==id);}
        {LicenseManager manager(migratedDirectory,{},clock);CHECK(!manager.status().newSessions && manager.status().trialEnds==utc-1);}
        std::filesystem::remove(migratedDirectory/L"state.bin");std::filesystem::remove(migratedDirectory);
    }
    auto sign=[&](const License& l){auto payload=licensePayload(l);Botan::PK_Signer signer(key,rng,"Pure");return licenseEnvelope(payload,signer.sign_message(payload,rng));};
    // Version-1 standard licenses remain usable, including persisted state.
    {
        auto legacyDir=directory/L"legacy";LicenseManager manager(legacyDir,publicKey,clock);
        License old;old.installation=manager.status().installation;randomBytes(old.id);old.organization="Legacy school";old.issued=utc;old.starts=utc;old.expires=utc+86400;
        auto payload=licensePayload(old);payload.resize(payload.size()-2);payload[5]=1;
        Botan::PK_Signer signer(key,rng,"Pure");auto envelope=licenseEnvelope(payload,signer.sign_message(payload,rng));
        CHECK(envelope[5]==1);auto parsed=verifyLicense(envelope,publicKey);CHECK(parsed.kind==LicenseKind::Standard && parsed.grace==LicenseGrace);
        writeLicenseFile(file,envelope);manager.importFile(file);
        {LicenseManager restored(legacyDir,publicKey,clock);CHECK(restored.status().phase==LicensePhase::Active);}
        old.issued++;old.expires++;writeLicenseFile(file,sign(old),true);manager.importFile(file);CHECK(manager.status().newSessions);
        std::filesystem::remove(legacyDir/L"state.bin");std::filesystem::remove(legacyDir);std::filesystem::remove(file);
    }
    // Signing-key rotation preserves the installed v1 license and identity,
    // then admits a newer short license from the new key. No file adds trust.
    {
        auto rotationDir=directory/L"rotation";auto oldPublic=key.raw_public_key_bits(),newPublic=wrong.raw_public_key_bits();
        InstanceId installation{};LicenseTime trialEnd{};License prior;
        {
            LicenseManager original(rotationDir,oldPublic,clock);auto status=original.status();installation=status.installation;trialEnd=status.trialEnds;
            prior.installation=installation;randomBytes(prior.id);prior.organization="Rotation school";prior.issued=utc;prior.starts=utc;prior.expires=utc+12*86400;
            auto payload=licensePayload(prior);payload.resize(payload.size()-2);payload[5]=1;Botan::PK_Signer signer(key,rng,"Pure");
            writeLicenseFile(file,licenseEnvelope(payload,signer.sign_message(payload,rng)));original.importFile(file);
        }
        {
            LicenseManager rotated(rotationDir,newPublic,clock,oldPublic);auto status=rotated.status();CHECK(status.newSessions && status.installation==installation && status.trialEnds==trialEnd && status.license->id==prior.id);
            License next=prior;randomBytes(next.id);next.issued=utc+1;next.starts=next.issued;next.expires=next.issued+300;next.kind=LicenseKind::Test;next.grace=0;
            auto payload=licensePayload(next);Botan::PK_Signer signer(wrong,rng,"Pure");auto envelope=licenseEnvelope(payload,signer.sign_message(payload,rng));
            CHECK(verifyTrustedLicense(envelope,{newPublic,oldPublic}).id==next.id);CHECK(verifyTrustedLicense(envelope,{oldPublic,newPublic}).id==next.id);
            rejects([&]{verifyLicense(envelope,oldPublic);});rejects([&]{verifyTrustedLicense(envelope,{});});rejects([&]{verifyTrustedLicense(envelope,{newPublic,std::vector<uint8_t>(31)});});rejects([&]{verifyTrustedLicense(envelope,{newPublic,oldPublic,newPublic});});
            auto broken=envelope;broken.back()^=1;writeLicenseFile(invalid,broken);rejects([&]{rotated.importFile(invalid);});CHECK(rotated.status().license->id==prior.id);
            Botan::Ed25519_PrivateKey untrusted(rng);Botan::PK_Signer thirdSigner(untrusted,rng,"Pure");
            writeLicenseFile(invalid,licenseEnvelope(payload,thirdSigner.sign_message(payload,rng)),true);rejects([&]{rotated.importFile(invalid);});CHECK(rotated.status().license->id==prior.id);
            auto foreign=next;randomBytes(foreign.installation);auto foreignPayload=licensePayload(foreign);writeLicenseFile(invalid,licenseEnvelope(foreignPayload,signer.sign_message(foreignPayload,rng)),true);rejects([&]{rotated.importFile(invalid);});CHECK(rotated.status().license->id==prior.id);
            writeLicenseFile(invalid,envelope,true);rotated.importFile(invalid);CHECK(rotated.status().license->id==next.id && !rotated.status().trialActive);
            rejects([&]{rotated.importFile(file);});CHECK(rotated.status().license->id==next.id);
            {LicenseManager restarted(rotationDir,newPublic,clock,oldPublic);CHECK(restarted.status().license->id==next.id && restarted.status().installation==installation);}
            const auto stored=readLicenseFile(rotationDir/L"state.bin",16384);
            {
                LicenseManager retired(rotationDir,oldPublic,clock);
                CHECK(!retired.status().newSessions && !retired.status().trialActive);
                CHECK(retired.status().message.find("signature")!=std::string::npos);
                retired.exportRequest(request);
                CHECK(parseActivationRequest(readLicenseFile(request))==installation);
                rejects([&]{retired.importFile(invalid);}); // no longer authorized
                rejects([&]{retired.importFile(file);});    // older than watermark
                CHECK(readLicenseFile(rotationDir/L"state.bin",16384)==stored);
                prior.issued=next.issued+1;randomBytes(prior.id);
                writeLicenseFile(file,sign(prior),true);
                retired.importFile(file);
                CHECK(retired.status().newSessions && retired.status().license->id==prior.id);
            }
            LicenseManager restarted(rotationDir,oldPublic,clock);
            CHECK(restarted.status().newSessions && restarted.status().installation==installation);
            std::filesystem::remove(request);
        }
        std::filesystem::remove(rotationDir/L"state.bin");std::filesystem::remove(rotationDir);std::filesystem::remove(file);std::filesystem::remove(invalid);
    }
    for(unsigned minutes:{1u,5u,30u}){
        auto shortDir=directory/("short-"+std::to_string(minutes));LicenseTime now=utc;Tick ticks=1000;
        LicenseClock shortClock{[&]{return now;},[&]{return ticks;}};
        LicenseManager manager(shortDir,publicKey,shortClock);License shortLicense;
        shortLicense.installation=manager.status().installation;randomBytes(shortLicense.id);shortLicense.organization="Short test";
        shortLicense.issued=now;shortLicense.starts=now;shortLicense.expires=now+minutes*60;shortLicense.kind=LicenseKind::Test;shortLicense.grace=0;
        auto envelope=sign(shortLicense);CHECK(envelope[5]==2);writeLicenseFile(file,envelope);manager.importFile(file);
        auto active=manager.status();CHECK(active.phase==LicensePhase::Active && active.newSessions && active.license->grace==0);
        CHECK(licenseStatusLabel(active)=="Test: Active");CHECK(licenseRemaining(active)=="Expires in "+std::to_string(minutes)+" min 0 sec");
        InstanceId admitted{},fresh{};randomBytes(admitted);randomBytes(fresh);CHECK(manager.admit(admitted));
        now=shortLicense.expires-1;ticks+=uint64_t(minutes*60-1)*1000;
        CHECK(licenseRemaining(manager.status())=="Expires in 0 min 1 sec");
        now++;ticks+=1000;auto expired=manager.status();CHECK(expired.phase==LicensePhase::Expired && !expired.newSessions);
        CHECK(licenseRemaining(expired)=="Expired - renewal required");CHECK(manager.admit(admitted));CHECK(!manager.admit(fresh));
        rejects([&]{manager.requireNew();});rejects([&]{manager.importFile(file);});
        {LicenseManager restarted(shortDir,publicKey,shortClock);CHECK(!restarted.status().newSessions && !restarted.admit(admitted));}
        manager.endExam();CHECK(!manager.admit(admitted));
        auto renewed=shortLicense;renewed.issued=now;renewed.starts=now;renewed.expires=now+minutes*60;randomBytes(renewed.id);
        writeLicenseFile(file,sign(renewed),true);manager.importFile(file);CHECK(manager.admit(fresh));
        ticks+=1000;now++;CHECK(manager.status().effectiveUtc==now);
        now-=3600;CHECK(manager.status().phase==LicensePhase::ClockWarning && !manager.status().newSessions);
        CHECK(licenseRemaining(manager.status()).find("Clock verification")!=std::string::npos);
        auto invalidKind=shortLicense;invalidKind.grace=LicenseGrace;rejects([&]{licensePayload(invalidKind);});invalidKind=shortLicense;invalidKind.expires=invalidKind.issued+30;rejects([&]{licensePayload(invalidKind);});
        auto badPayload=licensePayload(shortLicense);badPayload.back()=9;Botan::PK_Signer signer(key,rng,"Pure");
        auto badEnvelope=licenseEnvelope(badPayload,signer.sign_message(badPayload,rng));rejects([&]{verifyLicense(badEnvelope,publicKey);});
        envelope[5]=1;rejects([&]{verifyLicense(envelope,publicKey);});
        std::filesystem::remove(shortDir/L"state.bin");std::filesystem::remove(shortDir);std::filesystem::remove(file);
    }
    License license;
    {
        LicenseManager manager(directory,publicKey,clock);auto state=manager.status();CHECK(state.newSessions && state.trialActive && state.configured);manager.exportRequest(request);license.installation=parseActivationRequest(readLicenseFile(request));CHECK(license.installation==state.installation);
        randomBytes(license.id);license.organization="Karizmi Test Organization";license.issued=utc;license.starts=utc;license.expires=utc+86400;
        auto envelope=sign(license);CHECK(verifyLicense(envelope,publicKey).installation==license.installation);
        rejects([&]{verifyLicense(envelope,wrong.raw_public_key_bits());});
        auto tampered=envelope;tampered[30]^=1;rejects([&]{verifyLicense(tampered,publicKey);});tampered=envelope;tampered.back()^=1;rejects([&]{verifyLicense(tampered,publicKey);});
        rejects([&]{verifyLicense(std::vector<uint8_t>(3000),publicKey);});rejects([&]{verifyLicense(std::span(envelope).first(8),publicKey);});
        tampered=envelope;tampered[5]=3;rejects([&]{verifyLicense(tampered,publicKey);});
        writeLicenseFile(file,envelope);manager.importFile(file);CHECK(manager.status().newSessions);
        {LicenseManager reopened(directory,publicKey,clock);CHECK(reopened.status().newSessions && reopened.status().installation==license.installation && reopened.status().license->id==license.id);}
        InstanceId peer{};randomBytes(peer);CHECK(manager.admit(peer));
        std::vector<InstanceId> additional;
        for(int i=0;i<9;++i){InstanceId id{};randomBytes(id);CHECK(manager.admit(id));additional.push_back(id);}
        InstanceId eleventh{};randomBytes(eleventh);CHECK(!manager.admit(eleventh));for(auto& id:additional)manager.revoke(id);
        auto badRequest=activationRequest(peer);badRequest.push_back(0);rejects([&]{parseActivationRequest(badRequest);});
        auto other=license;randomBytes(other.installation);writeLicenseFile(invalid,sign(other));rejects([&]{manager.importFile(invalid);});CHECK(manager.status().license->id==license.id);
        auto broken=envelope;broken.back()^=1;writeLicenseFile(invalid,broken,true);rejects([&]{manager.importFile(invalid);});CHECK(manager.status().newSessions);
        auto conflict=license;randomBytes(conflict.id);writeLicenseFile(invalid,sign(conflict),true);rejects([&]{manager.importFile(invalid);});manager.importFile(file);CHECK(manager.status().license->id==license.id);
        // Not-yet-valid license can be imported, then becomes usable at its start.
        auto future=license;future.issued++;future.starts=utc+100;future.expires+=100;randomBytes(future.id);utc++;mono+=1000;writeLicenseFile(invalid,sign(future),true);manager.importFile(invalid);CHECK(!manager.status().newSessions && manager.status().phase==LicensePhase::Future);CHECK(licenseRemaining(manager.status()).starts_with("Valid in "));
        utc=future.starts;mono+=99000;CHECK(manager.status().newSessions);
        rejects([&]{manager.importFile(file);});CHECK(manager.status().license->id==future.id);
        // Expiry enters grace; exact grace boundary prevents additional peers.
        utc=future.expires;mono+=1000;CHECK(manager.status().newSessions && manager.status().phase==LicensePhase::Grace);CHECK(licenseRemaining(manager.status()).starts_with("License expired - grace ends in "));
        utc=future.expires+LicenseGrace;mono+=1000;CHECK(!manager.status().newSessions);CHECK(manager.admit(peer));
        InstanceId second{};randomBytes(second);CHECK(!manager.admit(second));
        manager.endExam();CHECK(!manager.admit(peer));
        rejects([&]{manager.requireNew();});
        // Renewal enables a new exam immediately without affecting credentials.
        license.issued=utc;license.starts=utc;license.expires=utc+86400;randomBytes(license.id);writeLicenseFile(file,sign(license),true);manager.importFile(file);CHECK(manager.admit(peer));
        manager.revoke(peer);utc=license.expires+LicenseGrace-1;CHECK(manager.status().newSessions);
        for(int i=0;i<20;++i){mono+=100;manager.tick();}CHECK(!manager.status().newSessions);CHECK(!manager.admit(peer));utc=license.expires+LicenseGrace+1;
    }
    {
        LicenseManager restarted(directory,publicKey,clock);CHECK(!restarted.status().newSessions);InstanceId id{};CHECK(!restarted.admit(id));
        utc-=3600;CHECK(restarted.status().clockWarning);CHECK(!restarted.status().newSessions);
    }
    // Restart watermark: small rollback tolerance versus a significant rollback.
    auto watermark=utc+3600;utc=watermark;
    {
        LicenseManager manager(directory,publicKey,clock);CHECK(!manager.status().clockWarning);utc-=299;CHECK(!manager.status().clockWarning);utc-=2;CHECK(manager.status().clockWarning);
        mono+=600000;CHECK(manager.status().clockWarning);utc=watermark+600;CHECK(!manager.status().clockWarning);
    }
    {LicenseManager manager(directory,publicKey,clock);utc-=3600;CHECK(manager.status().clockWarning);}
    RuntimeRecoveryTest::admission(std::make_shared<LicenseManager>(directory,publicKey,clock));
    auto corrupt=readLicenseFile(directory/L"state.bin",16384);corrupt.back()^=1;writeLicenseFile(directory/L"state.bin",corrupt,true);
    {LicenseManager manager(directory,publicKey,clock);CHECK(!manager.status().newSessions);rejects([&]{manager.exportRequest(request);});CHECK(readLicenseFile(directory/L"state.bin",16384)==corrupt);}
    rejects([]{parseLicenseDate("2026-02-30");});rejects([]{parseLicenseDate("11/11/2026");});
    // Test artifacts contain only ephemeral test keys in memory and protected state.
    for(const auto& path:{request,file,invalid,directory/L"state.bin"})std::filesystem::remove(path);std::filesystem::remove(directory);
    std::cout<<"Offline signature/import/renewal, protected restart state, clock and exam policy checks passed\n";return 0;
}catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
