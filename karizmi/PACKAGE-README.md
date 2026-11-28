# Karizmi EMS ? Development Preview

Windows 10/11 x64. Monitor Smarter. Examine Better. Stay Offline.

Current revision: click the Teacher license-status button to see remaining time. Updated owner tools can issue short test licenses (default 30 minutes) with no grace period; expiry blocks new exams and new pairings while an already-running exam may finish. New version-2 licenses require this updated Teacher. Existing version-1 standard licenses remain readable. Owner signing tools and private keys are excluded from these classroom packages. See [licensing instructions](LICENSING.md).

Teacher includes a three-day free trial from first launch. After 72 hours, new exams and pairings require a signed license; a running exam may finish. Open **License** for the trial deadline, activation-request export, and license import. See [LICENSING.md](LICENSING.md). Publisher verification-key setup is required to issue a renewal-capable build; no production signing key is included. Student notice, secure pairing, and GPL rights remain unchanged.

Keep all extracted files together. Run KarizmiTeacher.exe on the teacher computer or KarizmiStudent.exe on each student computer. Student requires the included vnchooks.dll. Portable launch does not install the optional service.

Both sides require an IPv4 peer-accessible LAN and Set up exam connection with UAC approval. Select Student in Teacher, enter the eight-digit Student code, and compare/confirm the phrase on both PCs. Open a tile to monitor; request control separately. Disconnect revokes pairing; closing the main window hides to tray; Exit quits. See [classroom instructions](CLASSROOM.md) and [service instructions](SERVICE.md).

Earlier developer-reported testing on three physical LAN laptops succeeded; it does not validate the latest build. Latest physical discovery/recovery acceptance and independent security review remain outstanding. See [technical specification](TECHNICAL-SPECIFICATION.md), [recovery evidence](RECOVERY-VALIDATION.md), and [UI evidence](UI-VALIDATION.md).

Derived from UltraVNC: https://github.com/ultravnc/UltraVNC. Preserve `LICENSE` (GNU GPL), `Botan-LICENSE.txt`, and [dependency notices](THIRD-PARTY-NOTICES.md). Corresponding source and build instructions: https://github.com/AKKarizmi/Karizmi-EMS. The release publisher must identify the exact source commit and provide its source archive; this general link alone does not establish binary/source correspondence.
