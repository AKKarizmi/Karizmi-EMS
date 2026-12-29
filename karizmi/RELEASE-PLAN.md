# Preparing a Karizmi EMS development preview

Proposed version **v0.9.0-preview.1**. The wire protocol remains 3. This procedure creates unpublished local assets. Only the maintainer can authorize publication, tags or changes to previous assets.

## 1. Establish the source

Review the [change record](../CHANGELOG.md), [audit report](../REPOSITORY-IMPROVEMENT-REPORT.md), [security guidance](../SECURITY.md) and [test matrix](TESTING.md). Resolve release gates and approve an exact source commit before distributing anything. Use a clean checkout, record `git rev-parse HEAD` and verify `git status --porcelain` is empty. Run `git diff --check` and `python karizmi/tools/check_repository.py`. Inspect the working tree and available history privately for secrets. Stage only reviewed files. Never substitute the historical tag hash for the current source revision.

## 2. Build in isolation

Follow the [build guide](../BUILD-KARIZMI.md). Use a fresh release tree and a new `out-preview` directory. Decide which verification keys are authorized before building. Pass the same public inputs to Teacher and the issuer and test rotation. Disposable CI builds and local snapshots are ineligible for customer activation. Preserve toolset versions, dependency locks, build results and test evidence. Treat all CI logs as diagnostics.

Restore the seven source archives and the matching vcpkg port recipes. A vcpkg binary cache may need a separate source restore. Check the baseline in the root vcpkg.json. Use the exact ports folder that matches the installed SPDX recipe hashes. Keep Botan's verified tarball. Build from third-party sources in a trusted environment and review patched source and build tools for completeness. Verify that a second clean checkout can build with the documented inputs.

## 3. Validate the release candidate

Run all six suites, then perform the privileged and physical matrix in an authorized lab. Check process exit codes, Windows crash events, recovery across address changes and live cross-target isolation. Compare each linked, bundled and embedded component with [the attribution inventory](THIRD-PARTY-NOTICES.md). Obtain independent security review and applicable GPL and commercial distribution advice. Review source availability, including scripts and any relevant installation information.

If using Authenticode, use the organization's approved signing system on the final build outputs before copying them into the matching role folders. Verify signatures and timestamps again after extraction. Code signing is separate from Ed25519 licensing. No certificate signing has been performed here.

## 4. Assemble local assets

Run from the root of the same clean Git tree as the build. In this example, `VCPKG_ROOT` points at the exact baseline recipes. Fill in [release notes](RELEASE-NOTES.md) before recording the approved source commit.

```powershell
.\karizmi\tools\Test-Packages.ps1 -PackageRoot .\karizmi\out-preview
python .\karizmi\tools\prepare_preview.py --packages karizmi/out-preview --recipes "$env:VCPKG_ROOT\ports" --output artifacts/preview
Get-Content .\artifacts\preview\SHA256SUMS
```

The tool refuses untracked inputs, mismatched staged files, existing output destinations, missing archives and unexpected role content. Its default requires a clean Git checkout. `--snapshot` is only for labeled development snapshots with a reviewed Git inventory. A snapshot records a base commit, not a release commit. Never publish one as an official source revision.

Deliverables include separate Teacher and Student x64 ZIPs, a matching source ZIP, release notes, provenance.json and SHA256SUMS. The source contains project code, build and test files, Botan and static port source archives, versioned recipes, patches and public verification inputs. The source tree contains publisher source but no issuer executable or private signing material. To rebuild the configuration from extracted source, use `-LicensePublicKeyFile .\rebuild\current.txt` and, when supplied, `-PreviousLicensePublicKeyFile .\rebuild\previous.txt`. Build tools and additional vcpkg host prerequisites may still require downloads. Do not assume byte-for-byte reproducibility.

## 5. Final review

Recompute each digest with `Get-FileHash -Algorithm SHA256`, extract in a clean folder and verify both roles and source instructions. Confirm the ZIPs contain no user state, test records, publisher binaries, profiles, dumps or private keys. Complete the [notes checklist](RELEASE-NOTES-TEMPLATE.md) with exact asset names, results, unresolved risks and upgrade instructions. Keep each release's corresponding source accessible alongside its binaries. With separate publication approval, use a new prerelease and leave historical releases intact.

## Existing archive checksums (not new release assets)

The earlier [archive inventory](ARCHIVE-INVENTORY.json) records these local hashes. The RAR contents were not validated. Historical packages lack demonstrated source-commit correspondence. Keep these records separate from new artifacts.

| Archive | SHA-256 |
| --- | --- |
| `out-recovery-status.zip` | `b7d0cee867e2def47274f20396d181c472a32d71fd975ce64fde1a4c3557c5ef` |
| `Student.rar` | `d2bc5d773edc24df5b1a78330018561031f08bb982d297cc289690a8d693d1ec` |
| `Student.zip` | `d0072fe660c6b0cacac6e01da28f920cbf7bb889cd2eb7b628bbd6c845b88e12` |
