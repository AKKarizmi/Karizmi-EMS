# Offline Teacher licensing

## License status and short test licenses (current revision)

Current packages are `out-license-status/Teacher` and `out-license-status/Student`. The clickable Teacher header shows license/trial state. Its dialog shows remaining time using the same protected effective clock as admission checks. Under one hour, the countdown includes seconds; longer periods show days, hours and minutes. The open dialog refreshes every second and transitions to pending, grace, expired or clock-warning status as appropriate. Import/export actions remain available. The header refreshes every minute and immediately after import; an open dialog also updates admission availability as it crosses expiry.

In the owner GUI (`build/release/KarizmiKeygen.exe`), select **Issue / renew license** and check **Test license (no grace)**. Enter a whole number of minutes from 1 to 1,440; the default is **30**. Date fields are disabled for tests. The preview shows the approximate deadline if issued now; the signed deadline in the success result is authoritative. Select the existing private signing key, activation request and new output filename, enter the organization and passphrase, then issue and import the `.klic` in the updated Teacher. The timer starts at issuance, not import or first use. No new key pair is needed.

CLI equivalent: `KarizmiLicenseIssuer.exe issue-test private.pem activation.kreq "School Name" 30 test-30min.klic`. Standard `issue` still uses calendar dates and seven-day grace. Test licenses have **zero grace**: expiry blocks new exams, restored-approval admission after relaunch and additional student pairings. Already-admitted students may finish/recover in the existing process exam. End exam or process termination ends that exception. Import/restart never resets the signed expiry and an expired paid/test license never falls back to the free trial. Existing three-day trial policy is unchanged.

New issuance uses license envelope/payload version **2**, adding a signed kind after the student count and using the signed grace field. Only standard/seven-day-grace or test/zero-grace combinations are accepted; test start equals issue time and duration is 1-1,440 whole minutes. Version 1 remains readable as a standard license. Older Teacher builds cannot import version 2 and must be updated. Activation-request format stays version 1; protected state stays version 2 because it already stores the opaque signed envelope. Installation identity and renewal watermarks are preserved. The new package uses the public key verified against `Hamza.klic`; private keys and customer licenses are excluded.

Validation includes signed 1-minute and 30-minute GUI issuance, invalid durations, tampering, legacy version-1 import/reopen, zero-grace boundaries, renewal, restart, rollback, current-exam continuation and an open countdown crossing expiry with an injectable clock. These checks do not change the machine clock or wait 30 real minutes. A real 30-minute classroom observation remains a separate manual acceptance test. See `build/license-status-build.log` and `build/release/Testing/Temporary/LastTest.log` for final build/check results. Earlier sections describe historical revisions where their behavior differs.

## Owner license issuer GUI

### Current build results (2026-11-28)

Classroom packages: `out-license-status`. Separate owner tools: `owner-tools-license-status` (also built under `build/release`). The embedded Teacher public key was checked against the public key that verifies `Hamza.klic`. Classroom packages were checked to exclude signing tools, key files, activation requests and customer licenses. Existing private keys were not read or changed.

| Check | Result |
| --- | --- |
| Core | Passed |
| Security | Passed |
| Licensing: v1/v2, zero-grace expiry, renewal, clock and restart | Passed with injectable clocks |
| Network | Passed |
| Issuer GUI: standard, renewal, signed 1/30-minute test issuance, bad password and overwrite rejection | Passed using disposable keys |
| Teacher UI: existing 68 layout combinations plus signed countdown crossing expiry | Passed; dialog/pairing state updated without reopening |
| Native x64 Teacher and Student build/package | Passed |
| Real 30-minute classroom observation and physical two-computer acceptance | Not performed in this revision |

The countdown UI test has its own UI thread and isolated state. It advances a test clock, not Windows time. Source and test evidence are included in this checkout; the tests do not claim independent security review or physical classroom performance.

Double-click `build/release/KarizmiKeygen.exe` for the GUI-only launcher, or open `build/release/KarizmiLicenseIssuer.exe` without arguments (or with `gui`). Both open the same themed issuer. All key generation and license issuance/renewal operations are available without PowerShell. The existing CLI commands remain available. Owner tools are excluded from Teacher/Student packages.

**Generate signing keys:** browse to two new output files, enter and confirm a 12–256 character printable ASCII passphrase, then choose **Generate keys**. Create a key pair only once and reuse it for renewals. Keep the encrypted private file and passphrase privately backed up; compile only the public verification file into Teacher. Changing the key pair requires a Teacher build with the matching public key.

**Issue / renew license:** select your existing encrypted private `.pem`, select the customer's `.kreq` exported from Teacher's License window, enter the organization, start date and last licensed UTC calendar day (`YYYY-MM-DD`), choose a new `.klic` output, and enter the private-key passphrase. The start defaults to today in UTC; clearing it also means today. Select **Issue / renew license**. The status shows the saved file, exclusive expiry and seven-day grace deadline. Send only the `.klic` to the customer for import through Teacher's License window. Renewals use the same installation request and key, with later dates and a new output filename. Issuance time comes from the owner's current UTC clock; an import with an identical issuance time but different payload is rejected, so allow at least a second between different renewals for one installation.

Passphrases are masked and cleared when signing starts or panels switch. Operations run in a worker thread; close is deferred until completion. Wrong passwords, malformed requests, invalid dates and write failures report errors. Existing key/license outputs are never replaced. The GUI and CLI use the same signing implementation. No production keys are generated by builds or tests.

Validation: `issuer_ui` uses disposable keys to exercise the real GUI key generation, wrong-password rejection, issuance/signature verification, renewal and overwrite protection, and both panels at 100%, 125%, 150% and 200% layout scales. Temporary keys are removed after testing. Test results are in `build/release/Testing/Temporary/LastTest.log`.

## Three-day free trial revision

Latest packages: `out-three-day-trial/Teacher` and `out-three-day-trial/Student`. Teacher permits normal monitoring for exactly 72 elapsed hours from the first initialization of its protected installation state. No activation file or verification key is needed during the trial. After the deadline, new exams and additional pairings require a valid signed license, with **no extra seven-day trial grace**. Existing admitted students may finish the current exam and recover until End exam or Teacher termination. The separate seven-day grace for an already purchased license is unchanged.

The License window displays the trial deadline in UTC. Restarting, updating, or ordinary reinstall with retained state does not reset it. State schema 2 stores the trial start inside the existing DPAPI-protected record. For pre-trial schema-1 installations, the previous recorded UTC watermark is used once as the trial anchor because their true first-launch time was not stored. Subsequent launches preserve that migrated anchor. Corrupt state fails closed. Removing protected state, patching the program, or restoring snapshots remains an offline enforcement limitation.

The paragraphs below describing an unconfigured build as immediately blocked apply to the earlier license-only version. This revision permits its initial trial but still needs a publisher-configured verification key to accept paid licenses afterward. An expired paid license never falls back to a new trial.

Trial regression coverage includes use without a verification key, preserved installation/deadline on reopen, the exact 72-hour boundary, no new admissions after expiry, current-exam continuation and End exam, clock rollback, and schema-1 migration without resetting the migrated deadline. Licensing, Network, and UI test fixtures use temporary state so running builds/tests does not start a customer's actual trial. Current build/test evidence: `build/three-day-trial-build.log` and `build/release/Testing/Temporary/LastTest.log`.

Final trial revision validation: both x64 packages built successfully; Core, Security, Licensing, Network, and UI all passed (five of five). The trial deadline/export/import window capture was inspected. No production signing key or activation file is included. Physical classroom recovery acceptance remains outstanding.

This feature checks a signed, installation-bound Teacher entitlement without a server. It does not process payments, delete applications, prevent copying, or change Student consent/pairing. Payment and issuance are handled manually by the publisher.

## Publisher setup — do this privately

The build produces two publisher tools in `karizmi/build/release`. Both stay outside Teacher and Student packages. No production private key is generated by the build or tests.

On your trusted Windows computer, create a private working folder outside the source tree and customer packages. Open `KarizmiKeygen.exe`, select that folder, enter and confirm your passphrase, then select **Generate keys**. The app saves `private-signing.pem` and `public-verification.hex` in the selected folder.

For custom output filenames, open an interactive console in your private working folder and run `KarizmiLicenseIssuer.exe`:

```powershell
.\KarizmiLicenseIssuer.exe keygen private-signing.pem public-verification.hex
```

Use a strong passphrase of 12 to 256 printable ASCII characters. Both tools mask or suppress passphrase entry. The private key is Ed25519 in password-encrypted PKCS#8 (PBKDF2/SHA-256, 600,000 iterations, AES-256/CBC). The public file contains 64 hexadecimal characters. Existing output files are protected from replacement. Use `KarizmiLicenseIssuer.exe issue` to sign licenses.

Back up the encrypted private key and its passphrase separately in protected offline storage. Restrict the working folder to yourself and trusted administrators. Do not commit keys/passwords, email private keys, or include them in application archives. Losing the key prevents issuing licenses for builds containing its public counterpart. Compromise requires a new key/build and reissuance; there is no immediate offline revocation channel.

Build distribution packages with **only the public file**:

```powershell
powershell -ExecutionPolicy Bypass -File karizmi/tools/Build-Apps.ps1 -SkipCore -SkipDependencies -PackageFolder out-customer -LicensePublicKeyFile C:\PrivateLicensing\public-verification.hex
```

Use `-SkipCore` only after the pinned Botan build includes the licensing modules; a full build enables them automatically. Omitting the public-key argument explicitly builds an unconfigured verifier rather than silently retaining an old CMake key. Such a build can export activation requests, but cannot activate or start monitoring. This delivery intentionally contains no production public/private key pair.

## Customer activation

1. Open Teacher and choose **License** in the classroom header.
2. Choose **Export activation request** and send the `.kreq` file to the publisher. It contains only format information and a random installation ID, not hardware identifiers, screen data, or pairing credentials.
3. After manually confirming payment, the publisher issues a `.klic` file for that request.
4. Customer chooses **Import signed license**. Teacher validates signature, installation binding, version, dates, ten-student allowance, and renewal ordering before replacing an existing license.
5. Complete normal firewall setup and pairing. Licensing never replaces authentication, matching-phrase confirmation, or Student notice.

## Issue and renew

```powershell
.\KarizmiLicenseIssuer.exe issue private-signing.pem Teacher-activation.kreq "Example School" 2027-01-31 ExampleSchool.klic
```

The expiry argument is required and is the **last licensed UTC calendar day**, inclusive. In this example the signed expiry boundary is 2027-02-01 00:00:00 UTC; its seven-day grace ends 2027-02-08 00:00:00 UTC, exclusive. Optionally append a start date in `YYYY-MM-DD` format. Default start is the current UTC day. Issuance uses current UTC time and a new random license ID. Use a new output filename for each issue.

For renewal, use the same installation request and signing key, a later issue timestamp, and the new explicit expiry date. The customer imports the renewal; valid changes apply immediately without re-pairing Students or enabling control. Older issue timestamps and conflicting licenses with an equal timestamp are rejected after a newer import. Reimporting the identical license is allowed. Allow at least one second between separately issued renewals for the same installation.

## Expiry policy

| State | New monitoring / pairings |
| --- | --- |
| No configured public key, missing license, invalid state | Blocked; License/export/import, discovery, and Exit remain accessible |
| Before validity begins | Blocked |
| Valid or within seven-day grace | Allowed, maximum ten admitted students |
| At/after grace deadline | New exams and additional pairings blocked |
| Significant clock rollback | New admissions blocked until Windows clock is corrected |

An exam starts with its first admitted pairing or restored approved peer and ends with **End exam** or Teacher termination. Students already admitted can continue and recover during that process after expiry or clock warning. Closing detailed viewers/hiding Teacher does not end the exam. Disconnect removes that student's admission. End exam removes all admissions. A relaunch does not restore the exam exception; saved pairing approvals still require a usable license to resume monitoring.

An exam intentionally kept running can outlast expiry indefinitely. This follows the selected finish-current-exam policy; it is not a hard payment cutoff. Student's Disconnect and Exit always remain available.

## Storage, time and recovery

Teacher stores the random installation identity, signed license, issuance watermark, and last-observed UTC time in user-DPAPI-protected `state.bin` beneath `%LOCALAPPDATA%\Karizmi\Licensing`. The directory has a protected ACL for the current user, administrators, and SYSTEM. Writes use a temporary file, flush, and atomic replacement. Invalid/corrupt existing state is not silently replaced with an activated state.

Checks run at startup/import, admission, and at least once per minute in Teacher. Effective time never moves backward during a process: it advances from monotonic elapsed time and observed UTC. A wall clock more than five minutes behind effective/protected time blocks new admissions. Correct the date/time; renewal alone does not reset the time watermark. Large mistaken forward clock changes can require publisher assistance/re-activation rather than silently rolling the state back.

Ordinary reinstall leaves activation usable if the same user's protected state remains. A new Windows account, state deletion, or machine migration needs a new activation request and reissue. This v1 does not provide a license-transfer/reset service or key-rotation migration wizard.

Fully offline checks cannot reliably resist a local administrator, executable patching, copying a whole machine snapshot, or deletion/restoration of protected state. The installation ID is not a hardware fingerprint. There is no payment webhook, internet time dependency, remote file deletion, or immediate revocation of disconnected installations.

Protocol remains 3 and Student does not enforce a licensing protocol. Older compatible Teacher builds therefore remain a possible bypass. This is entitlement enforcement in the official Teacher, not cryptographic organization enrollment or prevention of all unauthorized software use.

## Distribution and GPL

Include application executables, required capture files, licenses, and user documentation in customer packages. Exclude the issuer executable, private/public working files, customer activation requests/licenses, passwords, and test keys. The public verification value is embedded in Teacher builds; it is not secret.

Karizmi incorporates GPL-covered UltraVNC code. Activation does not authorize withholding corresponding source, removing license notices, or restricting recipients' GPL rights. Resolve the terms of commercial distribution before release. This mechanism is not a legal basis for proprietary redistribution restrictions and can be modified in a source build.

## Validation

See `build/licensing-core-build.log`, `build/licensing-app-build.log`, and the current CTest log. Licensing regressions use ephemeral test keys and injectable clocks without changing Windows time. They cover signatures, encrypted-key round trips, installation binding, malformed input, failed-import preservation, renewal ordering, validity/grace boundaries, clock rollback, protected restart state, exam admission/revocation, and runtime blocking of unlicensed restored approvals. Tests do not generate or ship production signing material.

Physical classroom network-switch performance, hostile-administrator resistance, and independent cryptographic review are not established by those tests. Earlier discovery/recovery issues remain separate acceptance work.

### Results matrix — 2026-11-11

| Check | Result |
| --- | --- |
| Core, Security, Licensing, Network, UI suites | All five passed in the final application build; `build/licensing-app-build.log` and `build/release/Testing/Temporary/LastTest.log` |
| Signed issuance/import and renewal | Passed with ephemeral in-memory Ed25519 test keys; wrong key/installation, tampering, malformed inputs, stale/equal-conflicting renewals, and failed-import preservation covered |
| Encrypted signing-key format | PBES2/PKCS#8 round trip and wrong-password rejection passed; no production key generated |
| Time and persistence | Grace boundary, fractional monotonic progression, rollback tolerance, restart watermark, valid-state reopening, and corrupt-state fail-closed behavior passed using injected time |
| Admission policy | Ten-peer bound, existing-exam continuation, explicit revocation/End exam, expired relaunch and runtime blocking of unlicensed restored approval passed |
| License UI | Window capture inspected: status, installation ID, export/import and Close are readable; `build/release/ui-screenshots/LicenseDialog.bmp`; existing 68 layout combinations passed |
| Issuer CLI entry point | Usage/help command verified with its expected exit code; real production issuance remains the publisher's private operation |
| Full interactive production activation / real expiry over days | Not exercised; application module/file flows tested with ephemeral keys and injected clocks |
| Physical classroom and external security review | Outstanding; this feature does not close prior network/discovery acceptance gaps |

Earlier core-build attempts exposed missing PBES2 support and a modal test-harness issue; the passing final application-build results supersede those failed attempts. The default package embeds an empty verification-key configuration, not a publicly known test key.
