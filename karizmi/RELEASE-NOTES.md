# Karizmi EMS · development preview

Proposed **v0.9.0-preview.1** for Windows x64. This local preparation is unpublished. The accompanying provenance manifest identifies whether the files are an uncommitted snapshot or a build from a specific source commit. Check SHA256SUMS before use.

## Changes

- Teacher and the matching issuer distinguish passphrase errors from key mismatch. Authorized overlap between two verification keys lets existing licenses continue to verify during planned rotation.
- Recovery keeps the shared credential through a lost final acknowledgement, rechecks eligible local addresses and reports connection stages. Student requires setup before replying to local discovery.
- Role packaging checks binaries, dependencies and notices. Optional Student service installation validates its input directory and known files. The build uses Botan 3.14.1.

## Installation and upgrade

For authorized evaluation only. End the previous exam and remove previous temporary access. Exit both applications. Upgrade Teacher and Student together. Remove the old optional service with its matching script before installing the replacement. Extract each complete role folder. Keep vnchooks.dll next to Student. Check the Teacher verification key configuration before relying on an existing license.

**Local test artifacts use disposable public keys.** Use an isolated Windows profile. These files cannot validate real institutional activation or substitute for a publisher-configured release. No Authenticode signing has been performed.

Start Student and accept its disclosure, open Teacher and set up exam access on both PCs. Complete code and phrase confirmation. Check View Only and a fresh frame. See the packaged README and classroom guide. Protocol 3 remains unchanged. Re-pair explicitly if an old approval is unavailable.

## Evidence and limitations

Local Windows x64 CTest passed core, security, licensing, network, issuer UI and layout. The native harness exercised 68 layout cases. Synthetic loopback tests used up to ten encrypted peers. The test matrix is in the source at `karizmi/TESTING.md`.

Physical adapter switching, two live students, full classrooms, service lifecycle, privileged firewall changes, long-duration performance and independent review remain outstanding. There is no production-readiness claim. Follow the source build instructions and retain [UltraVNC](https://github.com/ultravnc/UltraVNC), GPL, Botan and bundled dependency notices.
