# Karizmi EMS repository improvement report

**December 29, 2026 · Windows x64 · unpublished development snapshot**

## 1. Executive summary

Both role executables and the optional Student supervisor built locally. All six CTest suites passed, including a native GUI harness and ten encrypted loopback connections. The project now has a key-rotation guide, guarded issuer workflow, narrower discovery and firewall behavior, recovery fixes, release checks, a CI definition and a physical acceptance plan.

**Decision.** Use these artifacts for isolated evaluation. Keep public distribution on hold pending an approved source commit, publisher configuration, hosted build, live acceptance and independent review. No production key was generated, replaced or used. No release, existing asset, commit or tag was changed.

## 2. Original repository issues and audit baseline

The supplied workspace is an extracted directory without Git metadata. For comparison I used a separate public-history checkout and a private comparison index pointing at the working files. The public [main revision](https://github.com/AKKarizmi/Karizmi-EMS/commit/e5e0b60b4e6546ec805ee658843d323667033303) and [Final-Release](https://github.com/AKKarizmi/Karizmi-EMS/releases/tag/Final-Release) resolved to `e5e0b60b4e6546ec805ee658843d323667033303`. Five commits and 841 tracked paths were available. The November 28 licensing release listed Teacher.zip and Student.zip. This audit did not establish the exact build inputs for those published binaries.

The workspace already differed in 17 tracked paths and included an issuer header and an interim report. In particular, it contained an earlier local two-key implementation and issuer checks. The published source accepted one verification key despite the release text describing rotation. The work below preserves and extends the local fixes. File deltas are relative to the public revision and include that pre-existing work.

The initial inventory covered the repository structure, Karizmi headers, application sources, engine adapters, upstream integration points, scripts, tests, licensing, service, documentation, workflow and distribution inputs. The review concentrated on Karizmi execution paths. This was a maintainer-style engineering review with no independent security or legal certification.

## 3. Initial findings, priority and regression risk

| Priority | Finding and evidence | Planned fix and risk |
| --- | --- | --- |
| High | A stored signature rejected during startup also blocked exporting a replacement request in licensing.cpp. A newly generated key could replace the issuer selection even for a configured build. | Separate identity from signature errors and bind issuance to the configured signer. Preserve the issuance watermark and existing activation. |
| High | Writes and explicit revocation could race in runtime.cpp. A new rotation proposal after lost final acknowledgement could displace the last shared credential. | Serialize local admission, storage and revocation. Preserve the authenticated generation. Test interrupted rotation and restart. |
| High | Repeated clock samples could underflow a socket timeout. Discovery could retain a stale address or duplicate a saved endpoint. External firewall rules could allow discovery after removal. | Bound deadlines, deduplicate, refresh on subnet changes and gate replies. Avoid losing a valid reservation during an outage. |
| High | Unbound firewall ports were accepted. A queued refresh could race removal. Cleanup could target similar files without an owned service registration. | Enforce fixed listeners and ownership. Check removal ordering and service path. Avoid prompting from workers. |
| High | Dependency checks happened before restoration. Dirty packaging outputs could retain unrelated material. The Botan pin predated TLS fixes. | Correct build ordering, check hashes, validate exact role contents and preserve existing outputs. |
| Medium | Stale diagnostic copies, redundant tray updates, tracked Ninja state, contradictory onboarding and no project-specific hosted workflow. | Bound repeated work, clarify lifecycle, remove generated state and separate CI from physical acceptance. |

**Suspected and outstanding.** Prior physical tests reported discovery loss, new Student codes and reconnect failure after changing networks. Corrected mechanisms are plausible contributors. No physical reproduction, dump analysis or end-to-end adapter-switch run here establishes the exact field cause. Live multi-viewer focus and past crash reports also remain open.

## 4. Implemented solutions and work sequence

I recorded the initial audit before implementation, then addressed authorization, licensing, transport, service and packaging, followed by tests, documentation and final release checks. The work retains the native viewer and capture engines, protocol 3 and the existing disclosure and permission model.

Viewer detach resolves the actual marker on the same UI queue as attach. Stale control operations check the generation and marker. Ending a session clears retained tile images. Interrupted sessions without a frame show recovery progress. Routine display polling avoids copying the diagnostic deque. Student tray updates occur on state changes or registration loss. The upstream About dialog now formats its narrow configuration string with a matching bounded call.

## 5. Security and privacy improvements

- Use one bounded UTF-8 device label validator across pairing, discovery and protected approvals. Reject control characters, ambiguous IPv4 octets and invalid endpoint fields.
- Keep the existing mutually confirmed SRP and authenticated TLS path. Bound inbound handshake input to 256 KiB. Limit RFB by bytes and block count, reject empty blocks and retain control and output caps. The application-specific pairing composition remains subject to independent review.
- Serialize local approval mutation and reject stale saves after cancellation. Check role, protocol, identifier and ports on restoration. Try to invalidate a value when ordinary deletion fails and surface a sign-out warning if both operations fail.
- Validate fixed firewall ports and ownership before changes. Read back scope and edge settings. Attempt rollback on update failure. Run diagnostics before changing rules. Explicit removal blocks queued refreshes. A lost helper cannot prompt for elevation on a retry.
- Reject unexpected installation paths and reparse points in critical service locations. Verify the adjacent agent and SCM state, restrict installation ACLs and avoid cleanup without a matching service. Use only a signed-in user for the Student UI.
- Upgraded the Botan pin from 3.13.0 to 3.14.1 and checked its source hash. Review [Botan's security advisories](https://botan.randombit.net/security.html) and [release history](https://botan.randombit.net/news.html) again at release. The static dependency inventory has integrity checks. A comprehensive current vulnerability assessment of every third-party component remains outstanding.

## 6. Licensing improvements

Teacher accepts the authorized current and optional previous public key. v1 standard and v2 standard and short test licenses remain supported. The configured GUI and CLI issuer compare the full derived public key with the current key. The GUI distinguishes a failed unlock from an accepted passphrase with the wrong signing key. Generating a replacement pair requires acknowledgement in a configured GUI and never updates an installed build.

A previously trusted license that fails verification after key retirement can be replaced using its original protected installation ID. A failed import preserves the previous activation. A broken protected state blocks admission. Tests cover trial, grace, timed tests, tamper rejection, installation binding, issuer mismatch, restart and exam continuation. See [the licensing policy](karizmi/LICENSING.md). No previous signer is trusted after its removal from a rebuilt application. Disconnected older builds cannot be remotely revoked.

## 7. Network reliability and performance

Socket waits use a single deadline calculation and observe failed nonblocking connects. Discovery gates Student replies on setup and a directly connected source. Teacher validates replies, filters unusable addresses, refreshes the selected endpoint and retains a distinct authorized fallback. Recovery skips off-LAN saved addresses, rechecks adapter availability each second and limits repeated firewall work on stable adapters. Exact screen access follows authentication. Cached names and addresses cannot authorize monitoring.

Recovery retains the shared pending generation across successive proposals. Previous credential overlap is bounded to 30 seconds. The UI keeps the next retry and observer status separate from stale images. Existing limits remain ten peers, four simultaneous attempts, one control target and View Only after recovery. Synthetic throughput and timing appear in [TESTING.md](karizmi/TESTING.md). The passive physical sampler remains to be run.

## 8. Repository cleanup and secret review

The ignore rules cover generated builds, dependency caches, archives, logs, crash diagnostics, profiles, activation requests, licenses and keys. Narrower build patterns expose two existing upstream Borland scripts that were hidden by a global wildcard. They were left intact. Historical local package data was preserved and excluded.

A pattern scan covered the comparison inventory and 858 distinct blobs reachable from the five available commits. No confirmed credential was found. An initial broad pass also matched public assembly metadata and literal key-format markers. Historical filename review flagged two VNC profiles, two ZIPs and one RAR. The ZIP inventories and small text entries were checked. One ZIP included a profile. The RAR contents could not be verified with the available reader. This is a limited pattern scan. It cannot certify binary payloads, inaccessible history, all archives or the absence of secrets. Local ignored customer and key-related files remain private. No historical data was rewritten.

## 9. Documentation improvements

The root README now explains the classroom workflow, UltraVNC attribution, capabilities, architecture and evaluation limits. Real Win32 harness captures use test data. The source guide, classroom instructions, service guide, license rotation, privacy, contribution and release documentation separate current behavior from historical results. Customer folders carry current security instructions in place of historical test notes. The earlier inventory and validation records remain in the source.

## 10. CI implementation

The [Windows x64 workflow](.github/workflows/windows.yml) targets Windows Server 2022 and v143 on pushes and pull requests. It uses pinned actions, read-only contents access, disposable verification material, source archive caching, repository checks, script parsing, non-desktop CTest, compilation of the optional firewall fixture, warning counts, logs and two role artifacts. It neither runs privileged tests nor publishes releases. Actionlint checked the YAML locally. Actual GitHub runner execution requires an authorized push or pull request.

## 11. Files created or newly visible

- Root additions include `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `THIRD-PARTY-NOTICES.md`, `.github/workflows/windows.yml`, `docs/screenshots/README.md`, `docs/screenshots/teacher.png` and `docs/screenshots/student.png`.
- Under `karizmi/` the additions are `RELEASE-NOTES.md`, `TESTING.md`, `tests/transport_benchmark.h` and the tools `Initialize-Build.ps1`, `Measure-Classroom.ps1`, `Test-Packages.ps1`, `check_repository.py`, `prepare_preview.py` and `verify_dependencies.py`.
- This report and `karizmi/tools/issuer_gui.h` existed locally before this pass. Both appear as additions relative to the public revision. The previously ignored `omnithread/build-bcc32.bat` and `vncviewer/res/build-bcc32.bat` also appear as additions.

## 12. Files modified

The comparison has 21 additions, 58 modifications and two removals. The following groups cover the modified paths.

| Directory | Files |
| --- | --- |
| Root | `.gitignore`, `BUILD-KARIZMI.md`, `Build-Karizmi.ps1`, `README.md` |
| `karizmi/` | `.gitignore`, `CMakeLists.txt`, `Karizmi.Engine.props`, `dependencies.json`, `license_public_key.h.in` |
| `karizmi/` guides | `CLASSROOM.md`, `LICENSING.md`, `PACKAGE-README.md`, `PORTFOLIO-AUDIT.md`, `PORTFOLIO.md`, `README.md`, `RECOVERY-VALIDATION.md`, `RELEASE-NOTES-TEMPLATE.md`, `RELEASE-PLAN.md`, `SERVICE.md`, `TECHNICAL-SPECIFICATION.md`, `THIRD-PARTY-NOTICES.md`, `UI-VALIDATION.md` |
| `karizmi/include/karizmi/` | `approvals.h`, `classroom.h`, `core.h`, `firewall.h`, `licensing.h`, `network.h`, `runtime.h` |
| `karizmi/src/` | `app.cpp`, `approvals.cpp`, `classroom.cpp`, `classroom_ui.inc`, `core.cpp`, `firewall.cpp`, `licensing.cpp`, `network.cpp`, `pairing.cpp`, `runtime.cpp`, `student_service.cpp` |
| `karizmi/tests/` | `core_tests.cpp`, `firewall_integration_tests.cpp`, `issuer_ui_tests.cpp`, `license_tests.cpp`, `network_tests.cpp`, `ui_tests.cpp` |
| `karizmi/tools/` | `Build-Apps.ps1`, `Build-Core.ps1`, `Install-StudentService.ps1`, `Run-EngineBuild.ps1`, `Test-StudentService.ps1`, `Uninstall-StudentService.ps1`, `issuer_gui_main.cpp`, `keygen_gui.cpp`, `license_issue.h`, `license_issuer.cpp`, `signing_keys.h` |
| `winvnc/winvnc/` | `vncabout.cpp` |

## 13. Files removed and justification

The root `.ninja_deps` and `.ninja_log` were generated dependency and build-history caches. Builds recreate them under the ignored vendor build location. No project definitions, upstream sources, licenses, historical records or published packages were removed.

## 14. Build results

Windows 10 x64 build 19045, VS Build Tools 18, v145, MSVC 14.51.36231, CMake 4.3.1-msvc1, Ninja 1.13.2 and Python 3.12.2. A fresh staging directory used `-CleanBuild -SkipDependencies` with seven pre-restored release ports. Botan was compiled from the checked 3.14.1 archive. Subsequent builds reused that Botan and recompiled the application modules. The final package folder is `karizmi/build/v/karizmi/out-candidate`. Its test public keys have no retained matching signing key. Use a separate test Windows account. Do not use this build to replace a customer's configured Teacher.

| Local file | SHA-256 |
| --- | --- |
| KarizmiTeacher.exe | `5da1b8ad03df24e9dcc95a98d15b9294d3740b556d0b8e9ad9c50175b00bb669` |
| KarizmiStudent.exe | `6e3ecdbbc8571bcb38579ce13a56ab225ab0a89a555fc7d66e924e6ca2d3fd42` |
| KarizmiStudentService.exe | `ae1acf0b68e98eb18730b89062091db238438a056b6c3c6536bb729b7ce67094` |
| vnchooks.dll | `c0c20318974c5f5c69e223411df0011e44f63dc3cb935a6d61929014cb18e710` |

The role package checks found 17 Teacher files and 21 Student files. The two issuer binaries stay in the separate staged `karizmi/build/release` directory. See [build options](BUILD-KARIZMI.md) for a publisher-configured rebuild. The app and engine clean build did not demonstrate a from-empty vcpkg restore or byte-identical reproduction.

## 15. Automated results

Six of six suites passed in 18.40 seconds on the final candidate. The [full test matrix](karizmi/TESTING.md) lists coverage, commands, timings and synthetic results for one, three, five and ten encrypted peers. The final network suite included exact queue overflow and empty RFB rejection. The local UI harness verified 68 combinations. A non-desktop selection passed four of four before the last assertions. Negative package fixtures, three invalid key configurations and the existing-output guard were rejected as expected.

The final verification uses `git diff --check` with the public history and temporary index, including newly visible files. It checks 860 working source paths, local Markdown targets and private-material patterns. PowerShell parsing covers ten scripts, Python compilation covers the new tools, and actionlint 1.7.12 checks the workflow. All seven static archives, the Botan archive and 37 vcpkg recipe and patch files matched the recorded digests.

## 16. Failures and unexecuted tests

The initial sandbox run failed licensing and network storage tests. They passed with a normal Windows user profile. An intermediate service compile failure and a measurement-script parser failure were repaired. A clean compile still reports upstream and third-party warnings, notably integer conversions, pointer casts and macro definitions. The firewall integration fixture was compiled only. No elevation for rule or service changes, physical lab, current-binary live paired GUI, new Windows crash-event acceptance, Windows 11 run, v143 CI run, production licensing operation or Authenticode signing was performed.

## 17. Remaining limitations

The protocol targets local IPv4 Ethernet and Wi-Fi, fixed ports and the console desktop. Adapter polling, client isolation, network policy and external firewall rules can delay or prevent reconnection. Unreachable peers may need local revocation. There is no protected cross-path stale-rule manifest. Review stale rules with IT after relocation or abrupt helper loss. Offline licensing cannot resist a compromised endpoint, snapshot restore or modified executable. An admitted exam can outlast expiry. Read [security guidance](SECURITY.md).

## 18. GPL and distribution

Keep UltraVNC notices, the [GPL text](LICENSE) and applicable [dependency licenses](THIRD-PARTY-NOTICES.md). Provide the matching modified source, patches, public build inputs and build scripts with binaries. Confirm the final link inventory, resource rights, license compatibility, source completeness, any installation-information requirements and proposed commercial terms with counsel. Activation cannot remove GPL rights. Signing secrets and customer data stay private.

## 19. Required physical acceptance

Run the [manual matrix](karizmi/TESTING.md) on Windows 10 and 11. Include two real Students while one changes networks, a ten-PC soak, repeated control handoffs, fresh-frame checks, full-screen transitions, same-sign-in recovery, deliberate rotation interruptions, sign-out, Fast Startup, reboot and shutdown. Validate UAC, managed policy, service installation and removal and crash cleanup in an approved lab. Preserve actual process exits and redacted diagnostic evidence. The earlier developer-reported three-laptop test does not validate these artifacts.

## 20. Recommended version

Use **v0.9.0-preview.1** for a future reviewed prerelease. Keep the historical tag intact. The local source inventory is a snapshot relative to the public base. It has no approved commit of its own. Follow [the release plan](karizmi/RELEASE-PLAN.md) to produce commit-bound assets.

## 21. Readiness and task completion

| Task | Status | Evidence or gate |
| --- | --- | --- |
| Audit, source inventory and baseline comparison | Completed and verified | Five public commits and a separate comparison index |
| Licensing, rotation, current-exam admission | Completed and verified | Local signed fixtures, GUI, restart and negative tests |
| Transport, consent, approval and recovery | Partially completed | Local tests passed. Live field reproduction and independent review remain. |
| Firewall and service changes | Implemented but awaiting verification | Compiled and checked nonprivileged paths. Authorized lab pending. |
| Performance framework | Partially completed | Synthetic runs complete. Physical sampling and soak pending. |
| Cleanup, documentation and attribution | Completed and verified | Source inventory, links and package checks. Legal conclusions excluded. |
| Local x64 build and test suites | Completed and verified | v145, restored static ports, six passing suites |
| Hosted Windows CI | Implemented but awaiting verification | Local actionlint and non-desktop tests. No hosted execution. |
| Release provenance, physical and legal approval | Blocked | Requires an authorized source revision, hardware and external reviews |
| Production credentials, signing and publication | Not applicable | No authorization to generate production keys, commit, publish or change live assets |

The project is ready for isolated preview evaluation. Public release remains gated on the items above.
