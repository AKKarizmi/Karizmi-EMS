#Requires -RunAsAdministrator
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$serviceName = 'KarizmiStudent'
$destination = [IO.Path]::GetFullPath((Join-Path $env:ProgramFiles 'Karizmi Student'))
$service = Get-CimInstance Win32_Service -Filter "Name='KarizmiStudent'"
if (!$service) { throw 'No registered Karizmi Student service. Files were left untouched.' }
if ((Test-Path -LiteralPath $destination) -and
    ((Get-Item -LiteralPath $destination -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw 'Refusing cleanup through a reparse point.'
}
if ($service) {
    $expected = '"' + (Join-Path $destination 'KarizmiStudentService.exe') + '"'
    if ($service.PathName -ne $expected) { throw 'The existing service does not belong to this package. No changes made.' }
    Stop-Service -Name $serviceName
    (Get-Service -Name $serviceName).WaitForStatus('Stopped',[TimeSpan]::FromSeconds(15))
    & sc.exe delete $serviceName
    if ($LASTEXITCODE) { throw 'Windows could not remove the service.' }
}
if (Test-Path -LiteralPath $destination) {
    $directory = Get-Item -LiteralPath $destination
    if ($directory.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Refusing cleanup through a reparse point.' }
    foreach ($file in @('KarizmiStudent.exe','KarizmiStudentService.exe','vnchooks.dll','LICENSE','THIRD-PARTY-NOTICES.md','TECHNICAL-SPECIFICATION.md','Botan-LICENSE.txt','README.md','SERVICE.md','CLASSROOM.md','SECURITY.md','UI-VALIDATION.md','RECOVERY-VALIDATION.md','LICENSING.md','Install-StudentService.ps1','Uninstall-StudentService.ps1')) {
        $path = Join-Path $destination $file
        if (Test-Path -LiteralPath $path -PathType Leaf) { Remove-Item -LiteralPath $path -Force }
    }
    $notices = Join-Path $destination 'third-party-licenses'
    if (Test-Path -LiteralPath $notices -PathType Container) {
        if ((Get-Item -LiteralPath $notices -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Unexpected notices directory link.' }
        foreach ($name in @('bzip2','libjpeg-turbo','liblzma','libsodium','minizip-ng','zlib','zstd')) {
            $dir = Join-Path $notices $name
            if (!(Test-Path -LiteralPath $dir -PathType Container)) { continue }
            if ((Get-Item -LiteralPath $dir -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Unexpected port directory link.' }
            $copyright = Join-Path $dir 'copyright'
            if (Test-Path -LiteralPath $copyright -PathType Leaf) { Remove-Item -LiteralPath $copyright -Force }
            if (!(Get-ChildItem -LiteralPath $dir -Force)) { Remove-Item -LiteralPath $dir }
        }
        if (!(Get-ChildItem -LiteralPath $notices -Force)) { Remove-Item -LiteralPath $notices }
    }
    if (!(Get-ChildItem -LiteralPath $destination -Force)) { Remove-Item -LiteralPath $destination }
}
Write-Host 'Karizmi Student service removed. Teacher and other VNC installations were not changed.'
