# Karizmi EMS technical specification

## 1. Scope

Development preview for an authorized, offline IPv4 classroom. The native Teacher application manages up to ten Student reservations and one controlled PC. Teacher and Student use the modified UltraVNC engines. The Karizmi application layer owns the network, authorization and user experience. Protocol version 3 is independent of the source release number and license file versions.

## 2. Windows x64 deployment

Run KarizmiTeacher.exe for classroom supervision. KarizmiStudent.exe uses the adjacent vnchooks.dll. KarizmiStudentService.exe is an optional console startup supervisor. Firewall helper mode is part of the respective application executable. The separate publisher tools KarizmiKeygen.exe and KarizmiLicenseIssuer.exe stay outside customer packages. The target operating systems are Windows 10 and Windows 11 x64. See the source tree’s TESTING.md for the scope of validation.

## 3. Internal architecture

The existing UltraVNC viewer and capture/server engines are retained. Shared Karizmi components implement security, framing, discovery, session state, approval storage, firewall setup, and UI coordination.

Each Teacher tile owns a `Runtime`, a synchronized `Session`, an encrypted transport, a viewer adapter, and its retained thumbnail. A shared `ClassroomResources` coordinator owns discovery, Teacher firewall setup, and a four-attempt concurrency budget. Ending one Student must not remove resources required by another.

Engine integration uses the C-compatible callbacks in `include/karizmi/integration.h`. Attach, detach, control, display, thumbnail, and window-to-peer routing use process-local authenticated stream markers. Commands carry generations so old callbacks cannot target replacement connections. Viewer mutations run on the UI thread. Network work runs on workers. The viewer connection list is synchronized, with list locks released before destruction or worker joins.

RFB bytes are carried directly inside the authenticated encrypted transport. There is no plaintext localhost bridge. Legacy network/authentication and independent reconnect paths must not provide a bypass. The legacy untrusted-server prompt is skipped only for an exact stream registered as authenticated by Karizmi.

### Module map

| Path under `karizmi/` | Responsibility |
| --- | --- |
| `src/core.cpp`, `include/karizmi/core.h` | State machine, timers, rate limits, framing and bounds |
| `src/licensing.cpp` | Teacher entitlement, offline verification and protected state |
| `src/security.cpp` | SRP, HKDF, TLS policy, confirmation phrase |
| `src/pairing.cpp` | Bootstrap exchange, authenticated labels, confirmation |
| `src/network.cpp` | Sockets, discovery, encrypted queues, heartbeats |
| `src/runtime.cpp` | Pairing lifecycle, recovery, control acknowledgement, approval persistence |
| `src/approvals.cpp` | Windows-sign-in-scoped DPAPI approval store |
| `src/firewall.cpp` | Elevated helper, IPC, executable-scoped firewall rules |
| `src/classroom.cpp`, `src/classroom_ui.inc` | Discovery catalog, concurrency coordinator, grid and per-student commands |
| `src/app.cpp`, `src/teacher_keys.inc` | Shared native UI, stream registry, input routing and shortcut filtering |
| `src/teacher_engine.cpp`, `src/student_engine.cpp` | Native-engine adapters |
| `src/student_service.cpp` | Optional console-user startup supervisor |

## 4. Network topology and discovery

| Port | Protocol | Purpose |
| --- | --- | --- |
| 45900 | UDP | Application-specific discovery queries and replies |
| 45901 | TCP | Initial pairing and authenticated recovery bootstrap on Student |
| 45902 | TCP | Encrypted screen/control transport on Student |

Ports are fixed in the current UI. Advanced port changes are not implemented. Teacher initiates TCP connections. Discovery sends interface-specific IPv4 broadcast queries and receives unicast replies. Eligible adapters are active Ethernet/Wi-Fi interfaces. Arbitrary port scanning is not performed.

Teacher scans on startup, every five seconds, and on Scan now/manual retry requests. Replies carry protocol framing, query correlation, random 128-bit instance ID, endpoint, and a validated UTF-8 computer name of at most 128 bytes. Codes, code hashes, and reconnect secrets are not advertised. Catalog entries deduplicate by instance ID, update addresses, expire after 15 seconds, and are capped at 256. Advertised labels remain Unverified until pairing authenticates the device label.

Student gates replies on successful setup and an eligible local source. The responder refreshes its interface snapshot on demand at most once per second and rate-limits replies. Remove access disables responses even if another firewall rule permits traffic.

Discovery is refreshed by polling current adapter information, not Windows adapter-change notifications. Discovery replies grant no authorization. A saved tile can exist while the discovery list is empty. Network segmentation, AP client isolation, unavailable adapters, incompatible builds, or firewall policy can prevent discovery and connection. IPv6 discovery/transport is not supported.

## 5. Pairing and cryptographic transport

1. Student accepts the monitoring notice before making a code available. It generates eight decimal digits using Botan's system RNG and rejection sampling. Leading zeros are preserved. An unused code expires after five monotonic minutes.
2. Teacher selects a discovered Student and supplies its code. The shared pairing implementation also supports bounded candidate probing and aborts if multiple candidates authenticate. The classroom UI normally targets a selected device.
3. SRP-6a uses fixed `modp/srp/3072` and SHA-256. Salt is 32 bytes. Public values are 384 bytes and validated against the fixed group. Peer-selected alternatives are not accepted.
4. HKDF(SHA-256) derives a 32-byte external TLS PSK from the SRP secret. Context includes the protocol version, role context, both instance IDs, salt, and SRP public values. The numeric code is not used directly as an encryption key.
5. TLS 1.3 uses external PSK authentication, X25519 key exchange, and AES-128/GCM. TLS 1.2/DTLS are disabled. The implementation uses a no-op resumption manager, issues no persistent tickets, and does not use early application data or plaintext fallback. TLS Finished supplies mutual key confirmation for this application-specific composition.
6. Device labels/instance IDs are exchanged inside TLS. Both users compare and accept a six-word phrase derived from the authenticated TLS exporter. Device labels are not verified personal identities. The phrase uses six selections from a 16-word list. It is a human comparison aid, not a substitute for the cryptographic key.
7. Confirmation expires after at most 30 seconds, also bounded by the pairing deadline. After confirmation, Student supplies a random 256-bit recovery credential. A TLS exporter-derived ticket authenticates the separate encrypted screen stream. Successful connection invalidates the code.

Screen, input, authenticated identity, control, heartbeat, rotation, and disconnect messages use authenticated encryption. Discovery and the initial PAKE/recovery identifiers are bootstrap metadata, not secret application traffic. Reconnect bootstrap sends instance IDs and a derived credential identifier, never the credential itself. Independent review of the SRP/TLS composition remains required.

Student allows up to five failures per source per minute and twenty globally per minute, with a 60-second cooldown. Code regeneration does not clear counters. The limiter supports a four-active-attempt ceiling, but Student currently processes bootstrap handshakes serially. Counters are in memory and reset when the process restarts.

## 6. Wire framing and resource bounds

Protocol version is 3. Multi-byte integers use explicit network byte ordering, not packed native structures. Unsupported versions and malformed lengths are rejected.

| Header field | Bytes |
| --- | --- |
| Magic `0x4B41525A` (`KARZ`) | 4 |
| Protocol version | 2 |
| Message type | 2 |
| Payload length | 4 |
| Sequence number | 8 |

Header size is 20 bytes. Maximum general payload is 65,536 bytes. Bootstrap packet payload is bounded to 4,096 bytes. Encrypted receive sequences must match exactly. Reordered/replayed application messages are rejected. Text uses bounded, length-prefixed fields and rejects embedded NUL. Device names additionally require valid UTF-8 without control characters.

Message families include discovery, pairing, authenticated identity, confirmation or rejection, stream setup, heartbeat, disconnect, control, reconnect, credential rotation and framed RFB. Enum declarations also retain setup message identifiers that should not be interpreted as separate public entry points.

Inbound TLS handshakes have a 256 KiB byte budget. Transport bounds include a 16 MiB RFB receive queue with at most 65,536 nonempty blocks, 16 MiB queued outgoing payload, 1,024 outgoing messages, and 64 incoming non-RFB control messages. Exceeding bounds fails the transport. These are safety bounds, not guarantees of memory usage or frame rate under every engine condition.

## 7. Ownership and lifecycle

Normal state transitions are `Ready -> Pairing -> Confirming -> Connected -> Recovering`, with return to Connected after authenticated recovery and terminal Ended after revocation. Restored approvals start in Recovering. One Student reservation prevents takeover by another Teacher.

| Event | Behavior |
| --- | --- |
| Close detailed viewer | Hide viewer, release control, return to grid. Monitoring/thumbnail updates continue |
| Close Teacher main window | Hide to tray |
| Close Student window | Keep Student in tray |
| Transport or engine failure | Suspend input, retain last frame as STALE, retain reservation, attempt recovery |
| Disconnect | Revoke the selected pairing. Fresh pairing required |
| End exam | Revoke all Teacher pairings |
| Explicit application Exit | Stop monitoring, clean temporary firewall access, preserve sign-in approval |
| Crash/application relaunch in same Windows sign-in | Restore protected approval and attempt authenticated recovery after setup |
| Sleep/lock/network change | Intended to preserve approval. Recovery resumes in View Only |
| Sign-out/restart/shutdown/power loss | New authentication-session scope cannot reuse old approval. Fresh pairing required |

If a peer is unreachable during explicit revocation, it cannot receive that command. Its own user must release its retained reservation. Showing a saved tile does not establish live monitoring or current reachability.

## 8. Approval storage and rotation

Approval records are bounded and versioned, user-DPAPI encrypted, and stored in ACL-restricted volatile registry keys beneath `HKCU\Software\Karizmi\SessionApprovals-<AuthenticationId>\Teacher` or `\Student`. The authentication-session identifier comes from Windows token statistics. The serialized record also checks this scope, protocol, role, and schema version. Teacher stores at most ten peers. Student stores one.

Records contain local/peer instance IDs, bounded label/address/ports, current/pending/previous recovery credentials, previous-credential expiry, and input capability. Codes are not stored. Corrupt, incompatible, foreign-scope, or missing records do not authorize access. The volatile registry is not permanent enrollment. DPAPI is user-scoped, and current-user/admin compromise is outside its protection boundary.

Recovery authenticates with current or pending credentials as needed. Rotation persists pending state before acknowledgement and committed state before final acknowledgement. A bounded previous-key window supports a lost acknowledgement. Generation and exclusive session state prevent a second simultaneous owner. Every rotation transaction boundary has not yet been exhaustively failure-injection tested.

## 9. Recovery behavior and current repair

Authenticated heartbeats run every two seconds. Six seconds without authenticated received traffic or an immediate transport error triggers loss handling. Recovery retries immediately, then after 1, 2, 4, 8, and at most 10 seconds. It has no fixed 60-second expiry. Teacher permits at most four concurrent pairing/recovery attempts, with no overlap for an individual Student.

Names and IPs alone never transfer approval. A changed peer address must authenticate before Student updates the exact-address screen rule. Each successful recovery creates a replacement viewer generation and returns to View Only.

Reconnect now repairs a Connected-but-stuck transport while retaining approval, or advances a Recovering attempt. It does not authorize a revoked/unpaired device. A restored approval waits for per-run firewall setup. Missing local setup now reports R011 rather than misleadingly claiming an attempt is running.

A ready Student polls adapters every three seconds. While recovering it checks adapters every second, attempts rule refresh after an address change or failure and rechecks a stable rule set every ten seconds. Without an eligible adapter, it waits with its reservation intact. Teacher rejects recovery endpoints outside the current LAN, tries a changed discovery address for the reserved instance first and keeps the saved address as a fallback. Engine and send failures enter recovery. If the pending credential authenticates a later transaction, Teacher retains that shared generation before staging a new proposal. Approval writes and local revocation share a lock.

An earlier outage left Student displaying a fresh code while Teacher retried a saved approval. Physical adapter switching and the precise field cause remain unverified. If a peer lost its approval, disconnect the stale reservation and pair again with mutual confirmation.

## 10. Remote control and viewer behavior

Every initial connection and recovery starts in View Only. Teacher requests control. Student enforces capability/permission and sends an acknowledgement. Control On is shown only after acknowledgement. Physical Student keyboard/mouse input is not intentionally blocked.

One Teacher command router serves Ctrl+Shift+F12, the session toggle, and classroom commands. A focused viewer/window hierarchy identifies the target independently of the selected tile. Grid/session-details focus uses that context. Shortcut modifier presses are buffered. The shortcut and releases are consumed locally, auto-repeat is ignored, and ordinary Ctrl/Shift combinations retain their order.

Control transfer revokes the previous target and releases input before enabling another. Disabling control, external focus, switching students, viewer close, and transport failure release tracked injected input and suspend forwarding. Generation checks reject obsolete viewer commands. Student independently handles release on loss.

Full-screen entry/exit and focus transfers within the same viewer, its child windows, toolbar, and title bar preserve acknowledged control. A scoped transition guard ends after the transition and the foreground window is rechecked. An unrelated application revokes control. Retained native viewer full-screen shortcut is Ctrl+Alt+F12. Teacher control shortcut is Ctrl+Shift+F12.

Background framebuffer requests are capped at one per second. The detailed view allows up to ten per second. Requests coalesce instead of growing without bound. Tiles retain bounded 320 x 180 thumbnails and frame age. Stale images must not be presented as live observation. These are request limits, not promised delivered frame rates.

## 11. Firewall and privilege model

Set up exam connection requests UAC for a helper retained for the application run. The helper uses authenticated, access-controlled IPC tied to the initiating process/session and predefined firewall operations. Executable identity is derived locally. Requests are not arbitrary shell commands/program paths. Requests are serialized. Only the fixed port tuple is accepted. Explicit removal blocks queued refreshes until the next approved setup. Rules apply to Private, Public, and Domain profiles, with edge traversal disabled.

| Phase | Student-owned access |
| --- | --- |
| Ready/pairing | Discovery UDP and bootstrap TCP scoped to eligible local addresses/subnets |
| Connected | Screen TCP restricted to the authenticated Teacher's exact address. Initial bootstrap access removed |
| Recovering | Local-subnet discovery/bootstrap restored. Application accepts only the reserved peer's credential |
| Cleanup | Remove owned temporary rules. Preserve unrelated policy |

Teacher setup permits discovery replies. It does not add a general inbound screen-sharing rule. Rule configuration is read back before success is reported. Rule configured is distinct from Connection tested, which requires an authenticated connection. Existing broader allows can weaken effective restrictions. Explicit blocks and managed policy can still prevent access.

The helper watches its parent and attempts cleanup on exit/crash. Rule replacement attempts rollback on failure. Rollback can also fail. Remove access is independent of listener activity but revokes the session. Defender antivirus settings, network profile classifications, unrelated rules, and managed policy are not disabled or bypassed. A protected ownership manifest and relocation/stale-rule cleanup are not implemented.

## 12. Student service and disclosure

The optional `KarizmiStudent` service runs as LocalSystem from a protected Program Files installation and launches Student under the signed-in console user's account. It does not capture pre-login, adopt manually started instances, configure firewall rules, bypass notice/pairing, or provide privileged remote commands. RDP and multi-user capture are outside scope.

Service stop signals its child to exit, with a five-second fallback job termination. Exit/notice cancellation suppresses automatic relaunch for that logon until service restart. Console-session changes stop its child. Installation refuses an existing service/directory. Removal targets known owned files rather than recursively deleting arbitrary directories.

Student retains tray status, Open, Disconnect, and Exit. Explorer restart notification triggers icon registration. Failed registration opens the window so status/disconnect remain accessible. Monitoring notice and new-pair confirmation remain visible even though ordinary operation is quiet.

## 13. Admission and licensing

The shared Teacher license manager enforces trial, license, clock and ten-peer limits during new pairing and approval restoration. Admission applies for this exam only. An admitted peer may recover past expiry. End exam or process termination ends the exception. Sign-in-scoped pairing approvals are independent of the persistent Teacher installation. The protected state contains the random installation identity, trial origin, signed envelope and clock and issuance watermarks.

The application accepts bounded v1 and v2 Ed25519 signed licenses against its compiled current and optional previous public keys. The issuer signs v2. The previous key is for verification only. No executable learns a new trusted signer from a license. See [licensing](LICENSING.md) for rotation, renewal, test intervals and grace.

## 14. Build and validation

The modern build runs PowerShell, CMake, Ninja, the Microsoft C++ toolchain and MSBuild. Botan 3.14.1 and the seven static port source inputs are pinned in dependencies.json and the root vcpkg manifest. The C++20 modules and engine adapters link into the role executables. The release workflow validates the package allowlist, notices and x64 PE headers.

The local regression suites exercise state, cryptographic interoperability, loopback transport, protected storage, issuer UI and native layout. They cannot establish physical classroom capacity, firewall policy behavior, current field recovery reliability or independent security assurance. Consult the matching source snapshot for the test matrix, build procedure and known release gates. Follow [classroom guidance](CLASSROOM.md) for recovery diagnostics and [service guidance](SERVICE.md) for optional console startup.
