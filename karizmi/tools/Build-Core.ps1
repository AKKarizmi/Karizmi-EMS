[CmdletBinding()]
param([switch]$DeveloperEnvironment, [switch]$NonInteractiveTests, [switch]$SkipOwnerTools,
      [switch]$ReuseBotan, [switch]$SkipDownload, [switch]$CoreOnly, [string]$LicensePublicKeyFile = '', [string]$PreviousLicensePublicKeyFile = '')
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
if (!$DeveloperEnvironment) { . (Join-Path $PSScriptRoot 'Initialize-Build.ps1') }
Push-Location $root
try {
    $lock = Get-Content karizmi/dependencies.json -Raw | ConvertFrom-Json
    $vendor = Join-Path $root 'karizmi/vendor'
    New-Item -ItemType Directory -Force -Path $vendor | Out-Null
    if (!$CoreOnly) {
        $archive = Join-Path $vendor "Botan-$($lock.botan.version).tar.xz"
        if (!(Test-Path -LiteralPath $archive)) {
            if ($SkipDownload -or $ReuseBotan) { throw "Missing dependency archive: $archive" }
            Invoke-WebRequest -UseBasicParsing -Uri $lock.botan.url -OutFile $archive
        }
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $lock.botan.sha256) { throw 'Botan source checksum mismatch.' }
        $stamp = Join-Path $vendor 'botan-build/source.sha256'
        if ($ReuseBotan) {
            if (!(Test-Path -LiteralPath $stamp) -or (Get-Content -Raw -LiteralPath $stamp).Trim() -ne $lock.botan.sha256) {
                throw 'Cached Botan build is absent or from another version. Rebuild without -SkipCore.'
            }
        } else {
            $source = Join-Path $vendor "Botan-$($lock.botan.version)"
            if (!(Test-Path -LiteralPath $source)) {
                & python -c "import sys,tarfile; tarfile.open(sys.argv[1]).extractall(sys.argv[2],filter='data')" $archive $vendor
                if ($LASTEXITCODE) { throw 'Botan extraction failed. Python 3.12+ is required.' }
            }
            Push-Location $vendor
            try {
                & python (Join-Path $source 'configure.py') --cc=msvc --os=windows --cpu=x86_64 --build-targets=static --build-tool=ninja --with-build-dir=botan-build --minimized-build --enable-modules=srp6,tls13,auto_rng,system_rng,hkdf,sha2_32,aes,gcm,x25519,hex,ed25519,pbkdf2,cbc,pem,pbes2 --without-documentation --msvc-runtime=MT --extra-cxxflags=/FIalgorithm
                if ($LASTEXITCODE) { throw 'Botan configuration failed.' }
                & ninja -f botan-build/build.ninja -j 4
                if ($LASTEXITCODE) { throw 'Botan compilation failed.' }
                Set-Content -LiteralPath $stamp -Value $lock.botan.sha256 -Encoding Ascii
            } finally { Pop-Location }
        }
    }
    $security = if ($CoreOnly) { 'OFF' } else { 'ON' }
    $licenseKey = ''
    if ($LicensePublicKeyFile) { $licenseKey = (Get-Content -LiteralPath $LicensePublicKeyFile -Raw).Trim(); if ($licenseKey -notmatch '^[0-9A-Fa-f]{64}$') { throw 'Expected an Ed25519 public key hex file.' } }
    $previousLicenseKey = ''
    if ($PreviousLicensePublicKeyFile) { $previousLicenseKey = (Get-Content -LiteralPath $PreviousLicensePublicKeyFile -Raw).Trim(); if ($previousLicenseKey -notmatch '^[0-9A-Fa-f]{64}$') { throw 'Expected a previous Ed25519 public key hex file.' } }
    & cmake --fresh -S karizmi -B karizmi/build/release -G Ninja -DCMAKE_BUILD_TYPE=Release "-DKARIZMI_SECURITY=$security" "-DKARIZMI_LICENSE_PUBLIC_KEY_HEX=$licenseKey" "-DKARIZMI_LICENSE_PREVIOUS_PUBLIC_KEY_HEX=$previousLicenseKey"
    if ($LASTEXITCODE) { throw 'Karizmi configuration failed.' }
    $targets = @()
    if ($SkipOwnerTools -and !$CoreOnly) {
        $targets = @('--target','karizmi_app','KarizmiStudentService','karizmi_core_tests','karizmi_security_tests',
            'karizmi_license_tests','karizmi_network_tests','karizmi_ui_tests','karizmi_issuer_ui_tests')
    }
    & cmake --build karizmi/build/release @targets
    if ($LASTEXITCODE) { throw 'Karizmi compilation failed.' }
    $filter = @()
    if ($NonInteractiveTests) { $filter = @('-LE','desktop') }
    & ctest --test-dir karizmi/build/release --output-on-failure --no-tests=error @filter
    if ($LASTEXITCODE) { throw 'Karizmi tests failed.' }
} finally { Pop-Location }
