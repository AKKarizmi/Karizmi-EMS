// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "karizmi/licensing.h"
#include <botan/auto_rng.h>
#include <botan/ed25519.h>
#include <botan/hex.h>
#include <botan/pkcs8.h>
#include <stdexcept>
#include <string_view>

namespace karizmi {

inline std::string generateSigningKeys(const std::filesystem::path& privatePath,
                                const std::filesystem::path& publicPath,
                                std::span<const uint8_t> passphrase,
                                std::span<const uint8_t> confirmation) {
    if (passphrase.size() < 12 || passphrase.size() > 256)
        throw std::runtime_error("Use a passphrase of 12 to 256 printable ASCII characters.");
    for (auto character : passphrase) {
        if (character < 32 || character >= 127)
            throw std::runtime_error("Use printable ASCII characters in the passphrase.");
    }
    if (!equalSecret(passphrase, confirmation))
        throw std::runtime_error("Passphrases do not match.");
    if (privatePath.empty() || publicPath.empty() ||
        _wcsicmp(std::filesystem::absolute(privatePath).lexically_normal().c_str(),
                 std::filesystem::absolute(publicPath).lexically_normal().c_str())==0)
        throw std::runtime_error("Choose separate private (.pem) and public (.hex) files.");
    if (std::filesystem::exists(privatePath) || std::filesystem::exists(publicPath))
        throw std::runtime_error("A key output already exists. Choose new output paths.");

    Botan::AutoSeeded_RNG rng;
    Botan::Ed25519_PrivateKey key(rng);
    const auto pem = Botan::PKCS8::PEM_encode_encrypted_pbkdf_iter(
        key, rng, std::string_view(reinterpret_cast<const char*>(passphrase.data()), passphrase.size()),
        600000, "AES-256/CBC", "SHA-256");
    if (pem.find("ENCRYPTED PRIVATE KEY") == std::string::npos)
        throw std::runtime_error("Encrypted key export failed.");
    const auto pub = Botan::hex_encode(key.raw_public_key_bits());
    writeLicenseFile(privatePath, {reinterpret_cast<const uint8_t*>(pem.data()), pem.size()});
    try {
        writeLicenseFile(publicPath, {reinterpret_cast<const uint8_t*>(pub.data()), pub.size()});
    } catch (const std::exception&) {
        throw std::runtime_error("The encrypted private key was saved, but the public file could not be saved.");
    }
    return licenseKeyFingerprint(key.raw_public_key_bits());
}

}
