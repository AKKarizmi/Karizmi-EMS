// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "security.h"
#include <filesystem>
#include <functional>
#include <set>

namespace karizmi {
using LicenseTime = uint64_t; // UTC seconds since Unix epoch
constexpr LicenseTime LicenseGrace = 7 * 86400, ClockTolerance = 300;
constexpr LicenseTime TeacherTrial = 3 * 86400;
enum class LicenseKind : uint16_t { Standard=0, Test=1 };
struct License {
    InstanceId id{}, installation{};
    std::string organization;
    LicenseTime issued{}, starts{}, expires{};
    uint16_t students=10;
    LicenseKind kind=LicenseKind::Standard;
    LicenseTime grace=LicenseGrace;
};
struct LicenseClock {
    std::function<LicenseTime()> utc;
    std::function<Tick()> monotonic;
};
LicenseTime licenseUtc();
std::string licenseDate(LicenseTime time);
LicenseTime parseLicenseDate(const std::string& date);
std::vector<uint8_t> readLicenseFile(const std::filesystem::path& path,size_t maximum=8192);
void writeLicenseFile(const std::filesystem::path& path,std::span<const uint8_t> bytes,bool replace=false);
std::string installationText(const InstanceId& id);
std::vector<uint8_t> activationRequest(const InstanceId& id);
InstanceId parseActivationRequest(std::span<const uint8_t> bytes);
std::vector<uint8_t> licensePayload(const License& license);
std::vector<uint8_t> licenseEnvelope(std::span<const uint8_t> payload,std::span<const uint8_t> signature);
License verifyLicense(std::span<const uint8_t> envelope,std::span<const uint8_t> publicKey);
License verifyTrustedLicense(std::span<const uint8_t> envelope,const std::vector<std::vector<uint8_t>>& publicKeys);
std::vector<uint8_t> compiledLicenseCurrentPublicKey();
std::string licenseKeyFingerprint(std::span<const uint8_t> publicKey);
enum class LicensePhase { Unavailable, TrialActive, TrialExpired, Active, Grace, Expired, Future, ClockWarning };
struct LicenseStatus {
    bool newSessions=false,configured=false,clockWarning=false;
    bool trialActive=false;
    LicenseTime trialEnds=0;
    LicenseTime effectiveUtc=0;
    LicensePhase phase=LicensePhase::Unavailable;
    InstanceId installation{};
    std::optional<License> license;
    std::string message;
    std::vector<std::string> verificationKeyIds;
};
std::string licenseStatusLabel(const LicenseStatus& status);
std::string licenseRemaining(const LicenseStatus& status);
class LicenseManager {
public:
    explicit LicenseManager(std::filesystem::path directory={},std::vector<uint8_t> publicKey={},LicenseClock clock={},std::vector<uint8_t> previousPublicKey={});
    LicenseStatus status();
    void exportRequest(const std::filesystem::path& destination);
    void importFile(const std::filesystem::path& source);
    void requireNew();
    bool admit(const InstanceId& peer); // already admitted peers may finish/recover
    void revoke(const InstanceId& peer);
    void endExam();
    void tick();
private:
    LicenseStatus evaluate(); // caller holds mutex
    void persist();
    std::mutex mutex_;
    std::filesystem::path directory_;
    std::vector<std::vector<uint8_t>> publicKeys_;
    std::vector<uint8_t> envelope_;
    LicenseClock clock_;
    InstanceId installation_{};
    std::optional<License> license_;
    LicenseTime lastUtc_=0,latestIssued_=0,baseUtc_=0,lastSaved_=0;
    LicenseTime trialStarted_=0;
    Tick baseMono_=0;
    std::set<InstanceId> admitted_;
    std::string error_, storedLicenseError_;
};
}
