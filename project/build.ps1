[CmdletBinding()]
param(
    [ValidateSet('x64','x86')][string]$Architecture = 'x64',
    [ValidateSet('servers','gameserver','gateway','download','machine','farm','agent','global','shard','all')]
    [string[]]$Target = @('servers','gameserver'),
    [switch]$Release,
    [ValidateRange(1,64)][int]$Jobs = 8
)
. "$PSScriptRoot\common.ps1"
Push-Location $script:RepoRoot
try {
    $logDir = Join-Path $script:RepoRoot 'build\logs'
    New-Item -ItemType Directory -Force $logDir | Out-Null
    $log = Join-Path $logDir ("{0}-{1}.log" -f $Architecture,(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    $sdkBin = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' } |
        Sort-Object { [version]$_.Name } -Descending |
        Where-Object { Test-Path (Join-Path $_.FullName 'x64\mt.exe') } |
        Select-Object -First 1
    if ($Architecture -eq 'x86') {
        if (-not (Test-Path 'toolchain\msvc8sp1\VC\bin\cl.exe')) {
            throw 'Run powershell -ExecutionPolicy Bypass -File tools\setup.ps1 first.'
        }
        $mode = if ($Release) { 'release' } else { 'fast' }
        $oldMtDir = $env:OPENVSRO_MT_DIR
        try {
            if ($sdkBin) { $env:OPENVSRO_MT_DIR = Join-Path $sdkBin.FullName 'x64' }
            $ErrorActionPreference = 'Continue'
            & "$PSScriptRoot\build-x86.cmd" $Jobs $mode @Target 2>&1 | Tee-Object -FilePath $log
            $code = $LASTEXITCODE
        } finally {
            $env:OPENVSRO_MT_DIR = $oldMtDir
            $ErrorActionPreference = 'Stop'
        }
    } else {
        if ($Release) { throw 'x64 is an experimental port. Release builds are not enabled.' }
        Write-Warning 'Experimental x64 port: compilation errors are expected until the C++ ABI migration is complete.'
        $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
        if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer/vswhere is missing.' }
        $vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $vsRoot) { throw 'Install the Visual Studio C++ x64 tools and Windows SDK.' }
        $oldVsRoot = $env:OPENVSRO_VSROOT
        try {
            $env:OPENVSRO_VSROOT = $vsRoot
            $ErrorActionPreference = 'Continue'
            & "$PSScriptRoot\build-x64.cmd" $Jobs @Target 2>&1 | Tee-Object -FilePath $log
            $code = $LASTEXITCODE
        } finally {
            $env:OPENVSRO_VSROOT = $oldVsRoot
            $ErrorActionPreference = 'Stop'
        }
    }
    Write-Host "Build log: $log"
    if ($code -ne 0) { throw "Build failed ($code). See $log" }
    $binDir = if ($Architecture -eq 'x64') { 'build\x64\fast\bin' }
        elseif ($Release) { 'build\x86\release\bin' } else { 'build\x86\fast\bin' }
    & python -I "$PSScriptRoot\verify_pe.py" --architecture $Architecture --directory $binDir
    if ($LASTEXITCODE) { throw 'PE architecture verification failed.' }
} finally { Pop-Location }
