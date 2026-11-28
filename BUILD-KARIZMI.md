# Build the Karizmi exam apps on Windows

Use x64 Windows and Visual Studio 2022 with Desktop development with C++, the v142 compiler, matching v142 MFC headers, and a Windows 10 SDK. Install Git, NASM, and vcpkg. Add Git, NASM, and your bootstrapped vcpkg to PATH. Run `vcpkg integrate install` once for MSBuild.

Extract the source ZIP to a short writable path. Open **x64 Developer PowerShell for VS 2022** there and run:

```powershell
.\Build-Karizmi.ps1
```

The first build requires internet access for the pinned noVNC browser resources and vcpkg packages. The script prints the build output paths. Keep the original executable names. Use winvnc.exe with vnchooks.dll on the student station and vncviewer.exe on the supervisor PC.

## First two-PC test

1. On a test student PC, start the Server, set an exam-only authentication credential, and turn on the incoming connection prompt with rejection on timeout. For observation-only use, disable remote keyboard and mouse input in Server settings. Disable file transfers if the exam does not require them.
2. Open the Viewer on the supervisor PC and connect to the student PC by its LAN name or IP. Use a fresh profile to test the view-only default. Stored profiles retain their settings.
3. Verify that declining the student prompt prevents a session. Reconnect and allow it, check the displayed screen, and confirm that typing or clicking from the supervisor does not affect the student desktop.
4. Confirm the connected tray icon is distinct and the student can identify the active session. Disconnect, then check the prompt at 100% and 150% Windows display scaling.

The redesigned entry dialogs are the built-in English resources. Optional upstream language packs have separate dialog templates.
