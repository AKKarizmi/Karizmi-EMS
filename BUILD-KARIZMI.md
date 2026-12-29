# Building Karizmi EMS for Windows x64

Use [Build-Apps.ps1](karizmi/tools/Build-Apps.ps1) from the repository root. It builds the shared libraries, issuer, service and tests with CMake and Ninja, then builds the customized UltraVNC engines with MSBuild. The older root `Build-Karizmi.ps1` is a separate legacy UltraVNC workflow that may fetch browser resources. It does not produce these packages. Browser resources are unnecessary for this Karizmi configuration.

## Tools and environment

- Windows x64 with a normal signed-in user profile. Full tests require user DPAPI, local TCP loopback and a desktop.
- Visual Studio or Build Tools with Desktop development with C++, an x64 compiler, MSBuild and Windows SDK. The scripts default to v145 and the latest detected developer environment. Use `-PlatformToolset v143` for the engine projects with VS 2022. On a machine with multiple VS versions the switch alone does not select the CMake compiler.
- CMake 3.24 or newer, Ninja, Python 3.12+, Git, Windows PowerShell 5.1 and vcpkg. Use a current vcpkg checkout with a bootstrapped `vcpkg.exe`. Set `VCPKG_ROOT` if the VS bundled tool is unavailable. The scripts load the x64 environment through vswhere and VsDevCmd.
- A short working path on a local disk with write access. Use a new checkout and a new package folder. Initial restoration needs network access or a prepared dependency cache. Runtime operation is offline.

## Build and test

In a fresh checkout with VS 2022, run the following commands. Adjust the tool paths for the installed environment.

```powershell
$env:VCPKG_ROOT = 'C:\tools\vcpkg'
.\karizmi\tools\Build-Apps.ps1 -CleanBuild -PlatformToolset v143 -PackageFolder out-preview
.\karizmi\tools\Test-Packages.ps1 -PackageRoot .\karizmi\out-preview
```

For VS 2026 use `-PlatformToolset v145`. A build without an embedded public verification key supports development and the trial. To build the publisher tools and Teacher with matching keys, pass only trusted public verification files. The previous key is optional and must differ from the current one.

```powershell
.\karizmi\tools\Build-Apps.ps1 -PlatformToolset v145 -PackageFolder out-matched `
    -LicensePublicKeyFile C:\PublisherPublic\current.hex `
    -PreviousLicensePublicKeyFile C:\PublisherPublic\previous.hex
```

Each input contains exactly one 32-byte Ed25519 public key as 64 hexadecimal characters. Never supply the private PEM, customer files or passwords. Read [licensing](karizmi/LICENSING.md) before rotation. A generated build uses a fresh CMake configuration so omitted keys cannot leak through the previous cache.

| Option | Effect |
| --- | --- |
| `-CleanBuild` | Refuses known build or extracted Botan directories. Use a new tree. It never deletes a working tree. |
| `-SkipDependencies` | Reuse a trusted, previously restored vcpkg installation. Inventory and checksum checks still run. |
| `-SkipCore` | Reuse the matching compiled Botan and its checked archive. The Karizmi modules and tests are still configured and built. |
| `-SkipOwnerTools` | Omit issuer application targets from the requested build. The test harness still exercises issuing code. |
| `-NonInteractiveTests` | Exclude CTest label `desktop`. Protected user storage is still required. |
| `-PackageFolder out-name` | Set a fresh immediate subfolder of `karizmi`. Do not reuse old release or customer directories. |

The source lock in [dependencies.json](karizmi/dependencies.json) records Botan 3.14.1 SHA-256 and the seven engine port source SHA-512 values. The [manifest](vcpkg.json) fixes the builtin baseline. The build checks the installed vcpkg SPDX metadata and recorded release header, library and notice digests. It checks any matching cached source archives. A binary cache can omit source archives. Require all of them before preparing source distributions. Only use trusted build inputs and caches. Local inventories alone cannot authenticate a compromised toolchain.

```powershell
python .\karizmi\tools\verify_dependencies.py --sources --recipes "$env:VCPKG_ROOT\ports"
```

The recipes must match those at the pinned baseline, including exact patch files and line endings. See [release preparation](karizmi/RELEASE-PLAN.md). The reusable build caches live under `karizmi\vendor`. The source archive also includes the verification inputs and vcpkg port material for that candidate.

## Outputs

| Location | Contents |
| --- | --- |
| `karizmi\out-preview\Teacher` | KarizmiTeacher.exe, guides and license notices |
| `karizmi\out-preview\Student` | KarizmiStudent.exe, vnchooks.dll, supervisor, service scripts, guides and notices |
| `karizmi\build\release` | CMake binaries, CTest logs and publisher-only KarizmiKeygen.exe and KarizmiLicenseIssuer.exe |
| `karizmi\build\engine` | MSBuild role and engine outputs |
| `karizmi\build\release\Testing\Temporary\LastTest.log` | Last CTest run. Treat logs as local diagnostics. |

The default package folder is `karizmi\out`. Distribute only reviewed role folders with their matching source archive. Do not copy the whole build directory. [Testing](karizmi/TESTING.md) explains separate desktop, physical and privileged acceptance.

## Troubleshooting and CI

Use `. .\karizmi\tools\Initialize-Build.ps1` to load the tools for manual CMake commands. If a restored dependency is missing or mismatched, retry from a verified checkout without the skip switches. Keep existing installations intact. Do not turn off PowerShell policy or endpoint protection to get past a failure. A DPAPI failure in a restricted sandbox requires a normal test user profile.

The [Windows workflow](.github/workflows/windows.yml) uses v143, disposable public inputs and separate diagnostic and role artifacts. It runs headless suites and compiles the opt-in firewall target. Hosted execution is pending. The local clean build used v145 with pre-restored static ports. No byte-identical reproduction claim is made.
