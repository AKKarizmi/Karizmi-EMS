# Changelog

## Unreleased · proposed v0.9.0-preview.1

### Applications

- Teacher accepts a configured current and optional previous Ed25519 verification key for v1 and v2 licenses. The configured issuer checks its current key before writing. The issuer distinguishes failed decryption from a valid key belonging to a different build.
- A rejected stored signature leaves the protected installation available for a newer trusted renewal. The classroom license dialog updates through expiry. Trial, standard grace and short test policies stay distinct.
- Recovery tracks the last shared credential across interrupted rotation. Revocation and local approval writes are serialized. Discovery filters malformed, remote-subnet and unapproved requests, and recovery prefers a fresh address with the previous authorized address as a fallback.
- Socket timeouts, TLS handshake budgets and frame queues are bounded. Viewer teardown resolves its marker on the UI thread. The grid clears ended thumbnails and no longer copies diagnostic history on each refresh.
- The firewall helper validates fixed ports, ownership and rule scope. Removal blocks queued changes. Service installation and removal check paths and include dependency notices.

### Build and evidence

- Updated Botan to 3.14.1. Added static dependency inventory checks, an isolated build option, role package validation, source staging and SHA-256 manifests.
- Added a Windows CI workflow, automated license and transport regressions, loopback measurements and a physical classroom matrix. See [test results](karizmi/TESTING.md).
- Replaced the root overview, documented key rotation and retained historical records separately.

### Compatibility

Wire protocol 3 is unchanged. Upgrade both roles and the installed Student service as a unit. A saved approval still requires the same Windows sign-in and a current exam entitlement on Teacher. Review [release gates](karizmi/RELEASE-PLAN.md) before deployment.

## Historical release

[Final-Release](https://github.com/AKKarizmi/Karizmi-EMS/releases/tag/Final-Release) is the existing licensing update. The tag points to [e5e0b60](https://github.com/AKKarizmi/Karizmi-EMS/commit/e5e0b60b4e6546ec805ee658843d323667033303). Its source and published release text differ on key rotation. The published executables have not been matched to a verified rebuild.
