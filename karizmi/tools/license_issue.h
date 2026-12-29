// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "signing_keys.h"
#include <botan/pubkey.h>

namespace karizmi {
inline std::unique_ptr<Botan::Private_Key> checkedSigningKey(const std::filesystem::path& path,
    std::span<const uint8_t> pass,std::span<const uint8_t> expected){
    auto encoded=readLicenseFile(path,65536);
    std::string_view pem(reinterpret_cast<const char*>(encoded.data()),encoded.size());
    if(!pem.starts_with("-----BEGIN ENCRYPTED PRIVATE KEY-----"))throw std::runtime_error("Select a password-encrypted PKCS#8 signing key (.pem).");
    std::unique_ptr<Botan::Private_Key> key;
    try{key=Botan::PKCS8::load_key(encoded,std::string_view(reinterpret_cast<const char*>(pass.data()),pass.size()));}
    catch(const Botan::Exception&){throw std::runtime_error("Cannot unlock the signing key. Check the passphrase and selected file, or restore a backup if damaged.");}
    if(key->algo_name()!="Ed25519")throw std::runtime_error("Ed25519 signing key required.");
    auto publicKey=key->raw_public_key_bits();
    if(!expected.empty() && (expected.size()!=32 || !equalSecret(publicKey,expected)))
        throw std::runtime_error("Signing key mismatch. Passphrase accepted. Opened "+licenseKeyFingerprint(publicKey)+". Use the private key for "+licenseKeyFingerprint(expected)+" or rebuild Teacher and issuer together with the new public key. No license was written.");
    return key;
}
inline unsigned testLicenseMinutes(const std::string& text){
    if(text.empty() || text.size()>4 || text.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("Test duration must be a whole number of minutes (1-1440).");
    auto minutes=std::stoul(text);if(minutes<1 || minutes>1440)throw std::runtime_error("Test duration must be 1-1440 minutes.");return unsigned(minutes);
}
inline License issueLicense(const std::filesystem::path& privatePath,
                            const std::filesystem::path& requestPath,
                            const std::string& organization,
                            const std::string& lastDay,
                            const std::filesystem::path& output,
                            std::span<const uint8_t> pass,
                            const std::string& firstDay = "", unsigned testMinutes=0,
                            std::vector<uint8_t> expectedPublicKey=compiledLicenseCurrentPublicKey()) {
    // Validate customer data and paths before performing expensive key decryption.
    License license;
    license.installation = parseActivationRequest(readLicenseFile(requestPath, 64));
    license.organization = organization;
    license.issued = licenseUtc();
    if(testMinutes){
        if(testMinutes>1440)throw std::runtime_error("Test duration must be 1-1440 minutes.");
        license.kind=LicenseKind::Test;license.grace=0;license.starts=license.issued;license.expires=license.issued+uint64_t(testMinutes)*60;
    }else{
        license.starts = firstDay.empty() ? (license.issued / 86400) * 86400 : parseLicenseDate(firstDay);
        license.expires = parseLicenseDate(lastDay) + 86400;
    }
    randomBytes(license.id);
    auto payload = licensePayload(license);
    if (std::filesystem::exists(output))
        throw std::runtime_error("License output already exists. Choose a new filename.");
    auto key=checkedSigningKey(privatePath,pass,expectedPublicKey);
    Botan::AutoSeeded_RNG rng;
    Botan::PK_Signer signer(*key, rng, "Pure");
    auto signature = signer.sign_message(payload, rng);
    auto envelope=licenseEnvelope(payload,signature);
    verifyLicense(envelope,key->raw_public_key_bits()); // Verify before writing any output.
    writeLicenseFile(output, envelope);
    return license;
}
}
