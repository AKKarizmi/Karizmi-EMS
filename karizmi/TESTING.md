# Karizmi EMS test matrix

## Local results · December 29, 2026

Windows 10 x64 build 19045, VS Build Tools 18, MSVC 14.51.36231, v145, CMake 4.3.1-msvc1, Ninja 1.13.2, Python 3.12.2. The build used a separate working tree, a verified Botan 3.14.1 source archive and pre-restored x64-windows-static release inputs. Public verification keys were disposable. No production activation, firewall changes or service installation were part of the run.

The local clean build compiled Botan and the project. Follow-up builds recompiled the final discovery and network tests, added queue rejection tests and fixed one upstream narrow-string formatting error. The table uses the final candidate CTest run, which took 18.40 seconds.

| Suite | Result | Exercised here |
| --- | --- | --- |
| `core` | Pass · 0.05 s | Leading zeros, expiry boundaries, ownership, recovery beyond 60 seconds, retry scheduling, rotation, rate limits, malformed lengths, replay and unsupported versions |
| `security` | Pass · 0.14 s | Random code format, SRP agreement and rejection, role/identity binding, invalid public values, TLS exporter agreement and tamper rejection |
| `issuer_ui` | Pass · 9.08 s | Native key generation, bad passphrase, key compatibility check, renewal, short durations, overwrite prevention and DPI behavior |
| `licensing` | Pass · 0.75 s | v1/v2, trusted current/previous, unknown and retired keys, corrupt data, DPAPI restart, protected issuance order, failed import, trial, grace, injected clocks and active exams |
| `network` | Pass · 3.79 s | Encrypted byte stream and control messages, wrong secret, blocked read wakeup, reservation and rotation interruptions, endpoint deduplication, discovery scope, queue limits, firewall request validation, ten local peers and four simultaneous attempts |
| `ui_layout` | Pass · 4.15 s | 68 native layout cases across roles, state, window size and 96/120/144/192 DPI, keyboard routing and signed expiry while the dialog stays open |
| Configuration failures | Pass | CMake rejected malformed, duplicate and previous-only verification key configurations. |
| Role package checks | Pass | Teacher 17 files, Student 21. x64 headers, required notices, no extra files. A simulated extra license and missing capture DLL were rejected in an isolated copy. |
| Firewall integration executable | Compiled only | No privileged rule execution |
| Physical classroom / service | Pending | No new live student desktop, monitor transfer, adapter switch, service or UAC acceptance |
| Hosted workflow | Pending | Workflow checked locally with actionlint 1.7.12. No hosted build has been claimed. |

A restricted sandbox run initially failed licensing and networking because the tests require Windows user storage. The rerun used a normal signed-in desktop and isolated test stores. Earlier intermediate failures included a service compilation error and a PowerShell parser error in the measurement script. Both were corrected. The clean build reports conversion and macro warnings in dependencies and upstream sources. This is not a warning-free or bit-reproducible build.

An earlier three-laptop LAN demonstration was reported by the developer. Historical [recovery](RECOVERY-VALIDATION.md) and [layout](UI-VALIDATION.md) records apply to older builds. Live discovery and recovery failures after a network change remain open until reproduced and retested with the candidate.

## Running automated tests

Use a disposable Windows test account and a local desktop. Follow [the build instructions](../BUILD-KARIZMI.md). Use a dedicated machine or isolated lab network for network tests. The normal network suite includes a classroom discovery coordinator and synthetic loopback sessions. The test suites do not require UAC approval.

```powershell
. .\karizmi\tools\Initialize-Build.ps1
ctest --test-dir karizmi/build/release --output-on-failure --no-tests=error
ctest --test-dir karizmi/build/release --output-on-failure --no-tests=error -LE desktop
ctest --test-dir karizmi/build/release --output-on-failure --no-tests=error -L desktop
.\karizmi\tools\Test-Packages.ps1 -PackageRoot .\karizmi\out-preview
python .\karizmi\tools\check_repository.py
```

An earlier local non-desktop selection also passed all four suites in 4.35 seconds before the last queue assertions were added. Both assertions passed in the full candidate suite. The last CTest invocation replaces LastTest.log. Save individual logs privately if multiple runs are needed. The UI harness writes `karizmi/build/release/ui-screenshots`. Inspect the screenshots, tab order, disabled buttons, confirmation deadline and tray fallback. The harness uses sample data. See [capture provenance](../docs/screenshots/README.md).

To exercise packaging errors, work on a disposable copy. Add an empty test `.klic` to Teacher, then check a separate copy with the Student capture DLL omitted. Expect both validations to fail. A nonempty package destination must be rejected before any build writes into it.

## Transport measurements

```powershell
.\karizmi\build\release\karizmi_network_tests.exe --benchmark
```

One local sample used independent TLS connections on loopback, both ends in one process, 40 batches of 64 KiB per peer with payload comparison. One connection was then replaced and all links checked. Values are observations on this host, with no performance thresholds.

| Peers | Verified transfers | Wall s | CPU % of one core | Working set MiB | Aggregate payload MiB/s | Batch p95 ms | Replacement TLS ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 40 | 0.633 | 2.470 | 7.629 | 3.952 | 20.111 | 7.335 |
| 3 | 120 | 0.635 | 142.821 | 8.301 | 11.820 | 17.818 | 4.537 |
| 5 | 200 | 0.642 | 77.907 | 8.914 | 19.477 | 17.281 | 7.884 |
| 10 | 400 | 0.624 | 70.124 | 10.250 | 40.071 | 16.545 | 2.341 |

CPU uses process CPU time divided by wall time and may exceed 100% on multiple cores. These short runs showed large variation in CPU samples. Repeat on an idle system before comparing revisions. Batch time runs from the first send through validation of the last receiver. Replacement includes loopback socket establishment and fresh TLS. The benchmark excludes capture, rendering, physical networking, real RFB compression, full approval recovery and firewall updates.

## Physical classroom performance plan

Use an approved test classroom with synthetic desktop content. Record both binary hashes, Windows and network equipment versions, adapter speeds, display scaling, desktop resolution and workload. For each size run idle slides, scrolling text and moving video. Allow warm-up, then measure at least five minutes per workload with and without one detailed viewer. Include a full exam-length soak. Repeat on Ethernet and Wi-Fi.

```powershell
$teacher = Get-Process -Name KarizmiTeacher
.\karizmi\tools\Measure-Classroom.ps1 -Students 3 -TeacherPid $teacher.Id -Adapter 'Ethernet' -Seconds 300 -OutputFile .\karizmi\build\perf-three.csv
```

Use the exact adapter name. The passive script records machine-normalized Teacher CPU, working and private memory, thread and handle counts and adapter-wide throughput, including other traffic. Use a dedicated adapter and baseline. Measure Student usage separately. Record median and p95 values. Use synchronized clocks and a visible synthetic timestamp to measure end-to-end frame age. Record the last fresh frame, stale indication, adapter recovery, first fresh frame and control state. Avoid student-identifiable images and logs.

| Physical seats | Scenario | CPU / RAM / network | Frame latency / stability / recovery |
| ---: | --- | --- | --- |
| 1 | Baseline, full screen and reconnect | Pending | Pending |
| 3 | Control handoff while a peer changes network | Pending | Pending |
| 5 | Mixed activity and repeated viewer reopen | Pending | Pending |
| 10 | Extended exam, simultaneous loss and paced recovery | Pending | Pending |

## Manual acceptance checklist

- [ ] Test Windows 10 and 11 x64 with offline LAN and WLAN, physical monitors at 100%, 125%, 150% and 200%, keyboard navigation, resize, monitor transfer, tray restoration after Explorer restart and notice refusal.
- [ ] Verify wrong codes, cancellation, phrase mismatch, expiry, simultaneous Teacher attempts and takeover refusal. Check that a plaintext viewer cannot join. Use only approved, redacted lab traffic for packet-capture review.
- [ ] Pair two live Students. Verify control acknowledgement, server restriction, held keys and buttons, shortcut filtering, Alt-Tab, repeated full-screen transitions, switching targets, closing and reopening viewers, uninterrupted thumbnails and zero cross-target input.
- [ ] Disconnect Wi-Fi for more than a minute with a second Student online. Switch adapters, renew addresses, re-enable connectivity and test a manual retry. Confirm other tiles continue, stale frames are labeled, no new code is needed for a surviving approval and control resets to View Only.
- [ ] Interrupt each rotation stage with disposable test peers. Test explicit disconnect during recovery, ending an exam with one unreachable peer, both application restarts, lock, sleep, wake, Fast Startup, sign-out and unexpected reboot. Verify fresh confirmation after sign-in changes.
- [ ] Use separate Teacher profiles for first trial, standard, test and rotation approvals. Check renewal while an exam runs and import failure with an existing license. Confirm expired relaunch cannot monitor from a saved approval. Use the test clock for time boundaries.
- [ ] Require clean exit codes and no new Windows crash events for normal exit. Inspect authenticated setup, cleanup, memory and handle trends, and provide a record of unresolved failures.

## Privileged lab only

Run only with explicit administrator approval in an isolated disposable Windows environment. Compile the firewall fixture with `cmake --build karizmi/build/release --target karizmi_firewall_integration_tests`. Executing `karizmi\build\release\karizmi_firewall_integration_tests.exe` modifies temporary test rules. Compare before and after rule inventories. Exercise duplicate ownership, removal, UAC cancellation, policy blocks, multiple profiles, path changes, partial failure and helper termination. Check that no unrelated rule changed and that explicit removal survives queued retries.

With a reviewed fresh test package and no existing Student installation, `.\karizmi\tools\Test-StudentService.ps1 -PackageFolder out-preview` installs, checks startup and session identity, stops, restarts and removes the service. Follow [service guidance](SERVICE.md) for interactive lifecycle checks and inspect any leftovers privately. Never run these privileged tests automatically on a shared workstation or hosted runner.
