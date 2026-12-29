<!--
// This file is part of UltraVNC
// https://github.com/ultravnc/UltraVNC
// https://uvnc.com/
//
// SPDX-License-Identifier: GPL-3.0-or-later
//
// SPDX-FileCopyrightText: Copyright (C) 2002-2025 UltraVNC Team Members. All Rights Reserved.
//
-->

<img src="branding/karizmi.png" alt="Karizmi" width="76">

# Karizmi Exam Monitoring System

**Supervise a Windows classroom on the local network, with student confirmation and no cloud dependency.**

[![Windows x64](https://github.com/AKKarizmi/Karizmi-EMS/actions/workflows/windows.yml/badge.svg)](https://github.com/AKKarizmi/Karizmi-EMS/actions/workflows/windows.yml)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-55336f)
[![License](https://img.shields.io/badge/License-GPLv3-55336f)](LICENSE)
[![Downloads](https://img.shields.io/badge/GitHub-Releases-37323e)](https://github.com/AKKarizmi/Karizmi-EMS/releases/latest)

[Classroom guide](karizmi/CLASSROOM.md) · [Build](BUILD-KARIZMI.md) · [Test evidence](karizmi/TESTING.md) · [Security](SECURITY.md) · [Release plan](karizmi/RELEASE-PLAN.md)

## Overview

Karizmi EMS pairs a Teacher dashboard with Student applications on an IPv4 Ethernet or Wi-Fi network. A teacher can check the classroom at a glance, open one student's live view and request keyboard and mouse control when authorized. Internet access, cloud accounts and a pairing server are unnecessary at runtime.

The Windows capture and viewer engines come from **[UltraVNC](https://github.com/ultravnc/UltraVNC)**. Karizmi adds native classroom workflows, discovery, authenticated transport, session recovery, offline Teacher activation, firewall coordination and an optional console startup service.

**Development preview.** The local test results apply to the reviewed working tree. [Published downloads](https://github.com/AKKarizmi/Karizmi-EMS/releases) may contain older code. Plan a supervised pilot before an exam.

## What the applications do

| Area | Behavior |
| --- | --- |
| Classroom | Up to ten student tiles with frame age, detailed and full-screen viewing, and one active control target |
| Network | Automatic IPv4 discovery every five seconds and manual scan. Advertised names remain unverified. |
| Security and privacy | Eight-digit pairing code, confirmation phrase on both PCs, encrypted screen transport and View Only on connection |
| Sessions | Separate recovery per peer. Stale images are marked during an outage. Disconnect and End exam revoke approvals. |
| Teacher licensing | Three-day trial, signed offline renewal, grace and remaining-time display |
| Student | Initial monitoring notice and confirmation. Tray status, Disconnect, Open and Exit remain available. |
| Administration | UAC-approved, scoped firewall rules and optional Student service for console sign-in |

## Screenshots

These captures show the native Win32 layout tests at 96 DPI with sample data. The Teacher grid is empty and the Student code is a test fixture. No classroom images or live credentials are included.

| Teacher classroom | Student window |
| --- | --- |
| [![Teacher dashboard with ten available tiles](docs/screenshots/teacher.png)](docs/screenshots/teacher.png) | [![Student pairing and monitoring notice](docs/screenshots/student.png)](docs/screenshots/student.png) |

[Capture procedure](docs/screenshots/README.md)

## Download and installation

1. Review the [latest release](https://github.com/AKKarizmi/Karizmi-EMS/releases/latest), its source revision and known limitations. The historical [Final-Release](https://github.com/AKKarizmi/Karizmi-EMS/releases/tag/Final-Release) predates these changes. Use matching versions on both sides.
2. Verify package digests against trusted release information. Extract the entire Teacher and Student folders on their respective PCs. Keep `vnchooks.dll` next to `KarizmiStudent.exe`.
3. Use ordinary user accounts. With IT approval, choose **Set up exam connection** on each PC for that run. Keep Windows security controls enabled. The [optional service](karizmi/SERVICE.md) starts Student in the signed-in console session.

## Getting started

1. Open **Student** and read the monitoring notice. If authorized, accept it and open Student from the tray.
2. Open **Teacher**, check the license or trial and complete the approved setup on both PCs.
3. Use **Scan now** and select the intended device on the local network.
4. Enter the eight-digit code. Both users compare the entire phrase on their own screens and confirm only if it matches.
5. Verify **View only** and a fresh frame. Double-click a tile for detail. A stale frame means monitoring is unavailable.
6. When authorized, use **Ctrl+Shift+F12** in the focused viewer to request or release control. Wait for Student acknowledgement.
7. Choose **Disconnect** for one device or **End exam** for the whole class. Check both PCs if a device went offline. Closing a window leaves the session running.

## Architecture

```mermaid
flowchart LR
  subgraph T["Teacher PC"]
    UI[Classroom grid] --> Sessions[Per-student sessions]
    License[Offline license manager] -->|exam admission| Sessions
    Sessions --> Viewer[UltraVNC viewer]
    Viewer <-->|RFB| TNet[Karizmi network layer]
    Sessions --> TNet
    TNet --> TH[Approved firewall helper]
  end
  subgraph S["Student PC · repeated for each seat"]
    Service[Optional Windows service] -->|console sign-in| Agent[Student notice and tray]
    Agent --> State[Consent and session state]
    State --> SNet[Karizmi network layer]
    SNet <-->|RFB| Capture[UltraVNC capture and input]
    State -->|control permission| Capture
    SNet --> SH[Approved firewall helper]
  end
  TNet <-->|UDP 45900 discovery| SNet
  TNet <-->|TCP 45901 pairing or recovery| SNet
  TNet <-->|TCP 45902 authenticated TLS 1.3| SNet
  Sessions --> Pair[SRP-6a and mutual confirmation]
  Pair --> TNet
```

The engines exchange RFB directly through authenticated streams. A discovery reply grants no access. Each Student accepts one Teacher reservation. Recovery requires the approved peer's credential. [Technical specification](karizmi/TECHNICAL-SPECIFICATION.md)

**Technology stack** includes C and C++20, Win32, UltraVNC, RFB, Botan, SRP-6a, TLS 1.3, Ed25519 and Windows DPAPI. Development uses Visual Studio, MSBuild, CMake, Ninja, vcpkg, Python, PowerShell and GitHub Actions.

## Licensing and renewal

Teacher offers 72 hours from first use. Export an activation request to the publisher and import the signed institutional license for that installation. Standard licenses include seven days of grace. Short test licenses run for 1–1,440 minutes from issuance without grace. A running exam may finish with its admitted peers after expiry. New admissions and new exams require a usable entitlement. Student has no activation step.

Review the [activation and rotation guide](karizmi/LICENSING.md) before changing keys. Activation policy leaves recipients' open-source rights intact.

## Building from source

Use a fresh Windows x64 checkout with Desktop development with C++, Windows SDK, CMake 3.24+, Ninja, Git, vcpkg and Python 3.12+. From the root, the following example uses Visual Studio 2022 with v143.

```powershell
.\karizmi\tools\Build-Apps.ps1 -CleanBuild -PlatformToolset v143 -PackageFolder out-preview
```

The tested local toolchain used v145. A build without a publisher public key supports trial and development. Follow the [build guide](BUILD-KARIZMI.md) for verification keys, caches, CI and output paths.

```text
karizmi/
  include/karizmi/   Shared interfaces and engine boundary
  src/               Applications, protocol, runtime, licensing and service
  tests/             CTest targets and transport measurement
  tools/             Build, validation, service and publisher tools
vncviewer/           Adapted UltraVNC viewer
winvnc/              Adapted capture server and hooks
branding/            Karizmi icons and source artwork
.github/workflows/   Windows build and verification
```

## Validation and roadmap

Six local suites cover core logic, security, networking, licensing, issuer UI and layout. Synthetic transport tests include ten concurrent encrypted peers. The developer previously reported a three-laptop LAN demonstration. Neither result verifies the latest binaries with ten live desktops. See the [test matrix](karizmi/TESTING.md) and [repository report](REPOSITORY-IMPROVEMENT-REPORT.md).

Before wider deployment, repeat physical Wi-Fi and Ethernet changes, test two live students and full classes, exercise UAC and service lifecycle, run hosted CI, and complete independent security and distribution reviews. IPv6, pre-login capture and permanent device enrollment are outside this preview.

## Responsible use and contribution

Use Karizmi only for authorized educational monitoring and administration. Obtain permission, disclose monitoring and respect applicable law and institutional privacy obligations. Unauthorized monitoring may violate the law. See [security reporting](SECURITY.md) for private disclosure and deployment limits.

The public project is maintained under [AKKarizmi](https://github.com/AKKarizmi). Read [contributing](CONTRIBUTING.md) before opening a [non-sensitive issue](https://github.com/AKKarizmi/Karizmi-EMS/issues) or proposing changes.

## Attribution and license

With credit to **[UltraVNC and its contributors](https://github.com/ultravnc/UltraVNC)** for the remote-desktop engines. Retain upstream copyright and license notices. See the [GNU GPL v3 text](LICENSE) and [third-party attribution](THIRD-PARTY-NOTICES.md). Individual files retain their stated terms. Distribute corresponding source with the binaries.
