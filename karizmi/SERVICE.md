# Optional Student console startup

Use the portable Student first. Service deployment is an administrator operation for a reviewed Windows x64 package and an approved environment. Teacher needs no service.

## Install and verify

Extract the full Student package from a trusted source. Verify its SHA-256 and included files, then exit any manually launched Student. From an elevated Windows PowerShell window in the Student folder, run the following only under institutional policy.

```powershell
.\Install-StudentService.ps1
Get-Service -Name KarizmiStudent
Get-CimInstance Win32_Service -Filter "Name='KarizmiStudent'" |
    Select-Object Name, State, StartMode, PathName
```

The installer requires a new `%ProgramFiles%\Karizmi Student` directory, restricts writes to administrators and SYSTEM, copies known files and registers `KarizmiStudentService.exe` for automatic startup. An existing service or directory stops installation. Inspect any leftovers from a failed setup before retrying.

## Lifecycle and troubleshooting

The LocalSystem supervisor waits for a signed-in console user and starts the adjacent Student executable under that user's token. A managed job holds the child. The supervisor does not capture the login desktop, enroll devices, configure firewall policy or accept monitoring prompts. RDP and multiple simultaneous user desktops are outside scope.

The Student notice and normal pairing still apply. Confirm tray status, Disconnect and Exit in the user session. The service records a logon after a successful launch and skips further launches for that logon. After Exit, notice refusal or process loss, relaunch manually if authorized or have IT restart the service. A console-session change stops the managed child. Service stop requests exit and can terminate the managed job after five seconds. A separately launched copy is outside that job.

Check Windows service state and the Application event log privately on failure. Confirm the executable path, file permissions, console sign-in and the matching `vnchooks.dll`. Leave managed restrictions in place.

## Upgrade or remove

End any exam. From an elevated Windows PowerShell window outside the installed directory, use the uninstall script in the matching verified Student package.

```powershell
.\Uninstall-StudentService.ps1
```

The script requires a matching registered service path. It stops and removes that service and targets known files only. Inspect remaining files before installing a replacement. Stop and ask IT to investigate an unexpected path or reparse point. Service removal does not revoke approvals in another process. Sign out after the exam. Installation, removal and sign-in lifecycle tests are pending on a designated lab machine.
