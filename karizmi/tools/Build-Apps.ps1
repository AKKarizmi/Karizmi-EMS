[CmdletBinding()]
param([ValidateSet('v143','v145')][string]$PlatformToolset = 'v145', [switch]$SkipCore, [switch]$SkipDependencies,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$PackageFolder = 'out', [string]$LicensePublicKeyFile = '',
    [switch]$SkipOwnerTools, [switch]$NonInteractiveTests, [switch]$CleanBuild, [string]$PreviousLicensePublicKeyFile = '')
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
. (Join-Path $PSScriptRoot 'Initialize-Build.ps1')
Push-Location $root
try {
    $package = Join-Path $root "karizmi/$PackageFolder"
    if (Test-Path -LiteralPath $package) {
        if ((Get-Item -Force -LiteralPath $package).Attributes -band [IO.FileAttributes]::ReparsePoint -or
            (Get-ChildItem -LiteralPath $package -Force)) {
            throw 'Use a new, empty -PackageFolder. Existing packages and customer files are never merged or overwritten.'
        }
    }
    if ($CleanBuild) {
        $sourceVersion = (Get-Content karizmi/dependencies.json -Raw | ConvertFrom-Json).botan.version
        foreach ($path in @('karizmi/build/engine','karizmi/build/release','karizmi/vendor/botan-build',"karizmi/vendor/Botan-$sourceVersion",'rdr/x64','omnithread/x64','lzo/x64')) {
            if (Test-Path -LiteralPath $path) { throw "Clean build requires a fresh source directory. Found $path." }
        }
        if ($SkipCore) { throw '-CleanBuild cannot reuse a compiled Botan.' }
    }
    if (!$SkipDependencies) {
        $vcpkg = if ($env:VCPKG_ROOT) { Join-Path $env:VCPKG_ROOT 'vcpkg.exe' } else { Join-Path $installation 'VC/vcpkg/vcpkg.exe' }
        if (!(Test-Path -LiteralPath $vcpkg)) { $vcpkg = (Get-Command vcpkg).Source }
        & $vcpkg install --triplet x64-windows-static --x-install-root=karizmi/vendor/vcpkg_installed --x-buildtrees-root=karizmi/vendor/vcpkg-buildtrees --downloads-root=karizmi/vendor/downloads --x-packages-root=karizmi/vendor/vcpkg-packages
        if ($LASTEXITCODE) { throw 'UltraVNC dependency installation failed.' }
    }
    $dependencyRoot = Join-Path $root 'karizmi/vendor/vcpkg_installed/x64-windows-static'
    foreach ($required in @('include/zlib.h', 'lib/zlib.lib', 'lib/zstd.lib', 'lib/jpeg.lib', 'lib/turbojpeg.lib', 'lib/lzma.lib', 'lib/libsodium.lib', 'lib/minizip-ng.lib', 'lib/bz2.lib')) {
        if (!(Test-Path -LiteralPath (Join-Path $dependencyRoot $required))) { throw "Missing engine dependency $required. Run without -SkipDependencies." }
    }
    $notices = @(Get-ChildItem -LiteralPath (Join-Path $dependencyRoot 'share') -Filter copyright -Recurse -File)
    if (!$notices.Count) { throw 'Missing vcpkg copyright notices. Restore dependencies before packaging.' }
    foreach ($port in @('bzip2','libjpeg-turbo','liblzma','libsodium','minizip-ng','zlib','zstd')) {
        if (!(Test-Path -LiteralPath (Join-Path $dependencyRoot "share/$port/copyright") -PathType Leaf)) {
            throw "Missing vcpkg notice for $port."
        }
    }
    & python karizmi/tools/verify_dependencies.py
    if ($LASTEXITCODE) { throw 'Engine dependency metadata or integrity check failed.' }
    $coreOptions = @{
        DeveloperEnvironment = $true
        LicensePublicKeyFile = $LicensePublicKeyFile
        PreviousLicensePublicKeyFile = $PreviousLicensePublicKeyFile
        ReuseBotan = $SkipCore
        SkipOwnerTools = $SkipOwnerTools
        NonInteractiveTests = $NonInteractiveTests
    }
    & (Join-Path $PSScriptRoot 'Build-Core.ps1') @coreOptions
    if (!$?) { throw 'Shared component build failed.' }
    $botanVersion = (Get-Content karizmi/dependencies.json -Raw | ConvertFrom-Json).botan.version
    $props = Join-Path $root 'karizmi/Karizmi.Engine.props'
    foreach ($project in @('vncviewer/vncviewer.vcxproj','winvnc/vnchooks/vnchooks.vcxproj','winvnc/winvnc/winvnc.vcxproj')) {
        & msbuild $project /m /t:Build /p:Configuration=Release /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset" "/p:ForceImportBeforeCppTargets=$props" /p:PostBuildEventUseInBuild=false /p:PreLinkEventUseInBuild=false /p:CustomBuildAfterTargets= /p:CustomBuildBeforeTargets= /p:BuildProjectReferences=true /v:minimal /nologo
        if ($LASTEXITCODE) { throw "Build failed: $project" }
    }
    $teacher = Join-Path $root "karizmi/$PackageFolder/Teacher"
    $student = Join-Path $root "karizmi/$PackageFolder/Student"
    New-Item -ItemType Directory -Force -Path $teacher,$student | Out-Null
    Copy-Item -LiteralPath karizmi/build/engine/vncviewer/KarizmiTeacher.exe -Destination $teacher
    Copy-Item -LiteralPath karizmi/build/engine/winvnc/KarizmiStudent.exe -Destination $student
    Copy-Item -LiteralPath karizmi/build/engine/vnchooks/vnchooks.dll -Destination $student
    Copy-Item -LiteralPath karizmi/build/release/KarizmiStudentService.exe -Destination $student
    Copy-Item -LiteralPath karizmi/tools/Install-StudentService.ps1,karizmi/tools/Uninstall-StudentService.ps1 -Destination $student
    foreach ($destination in @($teacher,$student)) {
        Copy-Item -LiteralPath LICENSE -Destination $destination
        Copy-Item -LiteralPath "karizmi/vendor/Botan-$botanVersion/license.txt" -Destination (Join-Path $destination 'Botan-LICENSE.txt')
        Copy-Item -LiteralPath karizmi/PACKAGE-README.md -Destination (Join-Path $destination 'README.md')
        Copy-Item -LiteralPath karizmi/TECHNICAL-SPECIFICATION.md,karizmi/THIRD-PARTY-NOTICES.md -Destination $destination
        $noticeDir = Join-Path $destination 'third-party-licenses'
        New-Item -ItemType Directory -Force -Path $noticeDir | Out-Null
        foreach ($notice in $notices) {
            $relative = $notice.FullName.Substring((Join-Path $dependencyRoot 'share').Length + 1)
            $target = Join-Path $noticeDir $relative
            New-Item -ItemType Directory -Force -Path (Split-Path $target) | Out-Null
            Copy-Item -LiteralPath $notice.FullName -Destination $target
        }
        Copy-Item -LiteralPath karizmi/SERVICE.md,SECURITY.md,karizmi/CLASSROOM.md -Destination $destination
        Copy-Item -LiteralPath karizmi/LICENSING.md -Destination $destination
    }
    & (Join-Path $PSScriptRoot 'Test-Packages.ps1') -PackageRoot $package
    Write-Host "Built packages: $teacher and $student"
} finally { Pop-Location }
