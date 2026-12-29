# Karizmi EMS development guide

The [project overview](../README.md) describes the two Windows applications. Start with the [build guide](../BUILD-KARIZMI.md). Application logic lives here. The retained UltraVNC projects are integrated through [engine properties](Karizmi.Engine.props) and the [stream interface](include/karizmi/integration.h).

| Area | References |
| --- | --- |
| Exam setup and day-to-day use | [Classroom guide](CLASSROOM.md), [package instructions](PACKAGE-README.md), [service](SERVICE.md) |
| Protocol, sessions and storage | [Specification](TECHNICAL-SPECIFICATION.md), [security](../SECURITY.md) |
| Licensing and key rotation | [Offline activation](LICENSING.md) |
| Quality evidence | [Testing](TESTING.md), [audit and implementation record](../REPOSITORY-IMPROVEMENT-REPORT.md) |
| Packaging | [Release plan](RELEASE-PLAN.md), [notices](THIRD-PARTY-NOTICES.md) |

## Source map

- `include/karizmi` defines session, protocol, networking, licensing and engine contracts.
- `src/core.cpp` handles transitions, timers, limits and framing. `src/security.cpp` and `src/pairing.cpp` implement the authenticated session setup.
- `src/network.cpp` and `src/runtime.cpp` own bounded transport and per-peer workers. `src/classroom.cpp` coordinates discovery and admission attempts.
- `src/app.cpp` integrates Win32, tray status and authenticated stream callbacks. `src/classroom_ui.inc` implements the grid. `src/teacher_keys.inc` filters the control shortcut.
- `tests` contains ordinary, desktop and opt-in privileged targets. `tools` separates the publisher, build, package verification and optional service workflows.

## Historical material

[Recovery notes](RECOVERY-VALIDATION.md), [layout notes](UI-VALIDATION.md), [portfolio audit](PORTFOLIO-AUDIT.md), [portfolio text](PORTFOLIO.md) and [archive inventory](ARCHIVE-INVENTORY.json) preserve earlier evidence. They are superseded by the current specification and test matrix. Their results and checksums apply only to the versions they describe.
