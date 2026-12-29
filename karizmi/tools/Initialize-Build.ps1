$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio C++ Build Tools and the Windows SDK.' }
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$installation) { throw 'No Visual Studio x64 C++ toolchain found.' }
$devcmd = Join-Path $installation 'Common7/Tools/VsDevCmd.bat'
# Import the developer environment; no repository paths are interpolated into cmd.
$environment = & cmd.exe /d /c "call `"$devcmd`" -no_logo -arch=x64 `& set"
if ($LASTEXITCODE) { throw 'Cannot initialize Visual Studio environment.' }
foreach ($line in $environment) {
    if ($line -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process') }
}
foreach ($tool in @('cmake', 'ninja', 'python', 'nmake', 'cl', 'ctest', 'msbuild')) {
    if (!(Get-Command $tool -ErrorAction SilentlyContinue)) { throw "Missing $tool. See BUILD-KARIZMI.md." }
}
& python -c 'import sys; sys.exit(0 if sys.version_info >= (3, 12) else 1)'
if ($LASTEXITCODE) { throw 'Python 3.12 or newer is required.' }
