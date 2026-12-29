[CmdletBinding()]
param([Parameter(Mandatory)][string]$Project, [string]$PlatformToolset = 'v145')
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
. (Join-Path $PSScriptRoot 'Initialize-Build.ps1')
Push-Location $root
try {
    $props = Join-Path $root 'karizmi/Karizmi.Engine.props'
    & msbuild $Project /m /t:Build /p:Configuration=Release /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset" "/p:ForceImportBeforeCppTargets=$props" /p:PostBuildEventUseInBuild=false /p:PreLinkEventUseInBuild=false /v:minimal /nologo
    if ($LASTEXITCODE) { throw "Build failed: $Project" }
} finally { Pop-Location }
