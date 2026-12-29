[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot)
$ErrorActionPreference = 'Stop'
$common = @('LICENSE','Botan-LICENSE.txt','README.md','TECHNICAL-SPECIFICATION.md',
    'THIRD-PARTY-NOTICES.md','SERVICE.md','SECURITY.md','CLASSROOM.md','LICENSING.md')
$ports = @('bzip2','libjpeg-turbo','liblzma','libsodium','minizip-ng','zlib','zstd')
$root = (Get-Item -Force -LiteralPath $PackageRoot).FullName
function Get-CheckedFiles([string]$Directory) {
    foreach ($item in Get-ChildItem -LiteralPath $Directory -Force) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Package contains a link.' }
        if ($item.PSIsContainer) { Get-CheckedFiles $item.FullName }
        else { $item }
    }
}
$roles = @(Get-ChildItem -LiteralPath $root -Force)
if ($roles.Count -ne 2 -or ($roles | Where-Object { !$_.PSIsContainer -or $_.Name -notin 'Teacher','Student' -or
    ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) })) { throw 'Expected exactly Teacher and Student package folders.' }
foreach ($role in $roles) {
    $expected = $common + @("Karizmi$($role.Name).exe")
    if ($role.Name -eq 'Student') {
        $expected += @('KarizmiStudentService.exe','vnchooks.dll','Install-StudentService.ps1','Uninstall-StudentService.ps1')
    }
    $expected += @($ports | ForEach-Object { "third-party-licenses/$_/copyright" })
    $files = @(Get-CheckedFiles $role.FullName)
    foreach ($item in $files) {
        $name = $item.FullName.Substring($role.FullName.Length + 1).Replace('\','/')
        if ($name -notin $expected -or !$item.Length) { throw 'Unexpected or empty package file. Inspect the output privately.' }
        if ($name -match '\.(exe|dll)$') {
            $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($item.FullName))
            try {
                if ($reader.ReadUInt16() -ne 0x5a4d) { throw 'Invalid executable header.' }
                $reader.BaseStream.Position = 60
                $reader.BaseStream.Position = $reader.ReadUInt32()
                if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) { throw 'Expected x64 PE binary.' }
            } finally { $reader.Dispose() }
        } elseif (Select-String -LiteralPath $item.FullName -Quiet -Pattern '-----BEGIN .*PRIVATE KEY-----|github_pat_[A-Za-z0-9_]{40,}') {
            throw 'Possible private material in package text.'
        }
        $expected = @($expected | Where-Object { $_ -ne $name })
    }
    if ($expected.Count) { throw "Missing $($role.Name) package files: $($expected -join ', ')" }
    Write-Host "$($role.Name) passed package contents and x64 checks ($($files.Count) files)."
}
