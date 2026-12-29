> **Historical record.** This page describes an earlier revision. See [the current specification](TECHNICAL-SPECIFICATION.md) and [test matrix](TESTING.md) for the present preview.

# Portfolio and LinkedIn presentation

## Short project description

Karizmi EMS is a native C++20/Win32 examination-monitoring development preview that customizes UltraVNC capture and viewer engines for offline IPv4 LAN classrooms. Separate Teacher and Student applications combine device discovery, authenticated pairing, Botan TLS 1.3 transport, and a multi-session dashboard supporting up to ten reserved Students. Remote keyboard/mouse control is optional and permission-enforced.

## LinkedIn draft

I built Karizmi Exam Monitoring System to explore practical-exam monitoring without cloud infrastructure. The project integrates and customizes UltraVNC engines with native Windows interfaces, LAN discovery, authenticated pairing, encrypted communication, and per-student session management.

An earlier version worked in my functional test using three physical laptops on a LAN. This developer-reported milestone is separate from validation of the latest binaries: physical discovery/recovery retesting, broader classroom acceptance, and independent security review remain open. The project is a Development Preview.

Source and build documentation: https://github.com/AKKarizmi/Karizmi-EMS

## Suggested repository metadata

Description: Native C++/Win32 exam monitoring over offline LANs, built on UltraVNC with authenticated pairing and TLS 1.3. Development Preview.

Topics: `cpp`, `cpp20`, `win32`, `windows`, `ultravnc`, `remote-desktop`, `lan`, `exam-monitoring`, `tls13`, `botan`, `education`.

## Future demonstrations

No application screenshots were fabricated or published in this preparation. Capture actual latest-binary Teacher dashboard, Student discovery, pairing confirmation, multiple live monitored Students, and remote-control permission states. Use test identities, hide pairing codes/credentials and private desktop contents, record source commit and package hashes, and distinguish local simulation from physical-device footage. Add an unplug/replug demonstration only after the reported failure is reproduced and its repair accepted. Branding is not evidence of a running application.
