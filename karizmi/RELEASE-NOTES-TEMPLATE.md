# Karizmi EMS prerelease checklist

Copy this checklist into the release review. Update [the candidate notes](RELEASE-NOTES.md) with verified results before preparing public assets. Remove local-only assertions only when the actual candidate supersedes them.

- [ ] Record the approved semantic version, source commit URL, exact build command, architecture, toolchain, OS versions, protocol and public key rotation policy.
- [ ] List both role ZIPs, corresponding source, SHA256SUMS and provenance with final names and verified digests. Identify any valid Authenticode signature and timestamp explicitly.
- [ ] Explain changes, fixes, backward compatibility, activation, privacy notice, rights and any required fresh pairing.
- [ ] Verify fresh installation and upgrades, including the optional service, on supported platforms.
- [ ] Record CTest, desktop, privileged and physical results separately. State which tests failed or remain outstanding. Give topology and duration for performance claims.
- [ ] Review known network and lifecycle limitations with a rollback procedure. Keep matching previous packages available to the administrator.
- [ ] Confirm GPL and third-party materials, source availability, distribution review, independent security review and absence of private material.
- [ ] Obtain separate maintainer authorization before publication.
