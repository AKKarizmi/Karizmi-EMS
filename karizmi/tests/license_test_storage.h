// Test-only storage: never initialize the actual user's trial from regressions.
#pragma once
#include "karizmi/licensing.h"
struct TestLicenseStorage {
    std::filesystem::path directory;
    std::shared_ptr<karizmi::LicenseManager> manager;
    TestLicenseStorage(){karizmi::InstanceId id{};karizmi::randomBytes(id);directory=std::filesystem::temp_directory_path()/("Karizmi-Test-Trial-"+karizmi::installationText(id));manager=std::make_shared<karizmi::LicenseManager>(directory);}
    ~TestLicenseStorage(){manager.reset();std::error_code ignored;std::filesystem::remove(directory/L"state.bin",ignored);std::filesystem::remove(directory,ignored);}
};
