[CmdletBinding()]
param(
    [Parameter(Position=0)][string[]]$Target = @('complete'),
    [ValidateSet('x64','x86')][string]$Architecture = 'x64',
    [ValidateSet('Fast','Release')][string]$Configuration = 'Fast',
    [ValidateRange(1,64)][int]$Jobs = 8,
    [string[]]$BuildOption = @(),
    [switch]$Rebuild,
    [switch]$KeepGoing,
    [switch]$CleanOnly,
    [switch]$IncludeIDE
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$buildLock = $null
Push-Location $PSScriptRoot
try {
    if ($CleanOnly) {
        $cleanArgs = @('-I', 'project\clean.py')
        if ($IncludeIDE) { $cleanArgs += '--include-ide' }
        & python @cleanArgs
        if ($LASTEXITCODE) { throw 'Build cleanup failed.' }
        exit 0
    }
    foreach ($name in $Target) {
        if ($name -notmatch '^[a-zA-Z0-9_]+$') { throw "Invalid target name: $name" }
    }
    foreach ($option in $BuildOption) {
        if ($option -notmatch '^[A-Z_][A-Z_0-9]*=') { throw 'BuildOption must use NAME=VALUE syntax.' }
        if ($option -match '^(OUT|FAST)=') { throw 'Use Architecture and Configuration to select the output directory.' }
    }
    if (-not (Test-Path 'toolchain\ninja\ninja.exe')) { & "$PSScriptRoot\toolchain\fetch_ninja.ps1" }
    $needsClient = @($Target | Where-Object { $_ -in @('complete','client_suite','client','launcher','client_record_tests') }).Count -gt 0
    $needsMfc = $Architecture -eq 'x64' -and @($Target | Where-Object { $_ -in @('complete','client_suite','launcher') }).Count -gt 0
    $missingMfc = $needsMfc -and @(@('include\afxwin.h','include\atlbase.h','lib\x64\nafxcw.lib') | Where-Object {
        -not (Test-Path (Join-Path 'toolchain\atlmfc\14.44.35207' $_))
    }).Count -gt 0
    $needsRust = @($Target | Where-Object { $_ -in @('complete','certification','certification_tests') }).Count -gt 0
    $missingRust = $needsRust -and -not (Test-Path 'toolchain\cargo\bin\cargo.exe') -and -not (Get-Command cargo -ErrorAction SilentlyContinue)
    if (($Architecture -eq 'x64' -and $needsClient -and -not (Test-Path 'toolchain\dx9\x64\d3dx9.lib')) -or $missingRust -or $missingMfc) {
        & "$PSScriptRoot\project\setup_dependencies.ps1" -InstallRust:$missingRust
    }
    if (@($Target | Where-Object { $_ -in @('complete','server_suite','smc_all','certification') }).Count) {
        & python -I -B "$PSScriptRoot\project\runtime.py" --architecture $Architecture
        if ($LASTEXITCODE) { throw 'Private runtime configuration preparation failed.' }
    }
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vsRoot = $null
    $msvc = $null
    if ($Architecture -eq 'x64') {
        if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer/vswhere is missing.' }
        $vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $vsRoot) { throw 'Install the Visual Studio C++ x64 tools and Windows SDK.' }
        $msvc = Get-ChildItem (Join-Path $vsRoot 'VC\Tools\MSVC') -Directory |
            Where-Object { $_.Name -match '^14\.(3|4)\d\.' -and (Test-Path (Join-Path $_.FullName 'include\hash_map')) } |
            Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
        if (-not $msvc) { throw 'The source currently requires an installed MSVC v143 toolset (14.3x/14.4x).' }
    } elseif (-not (Test-Path 'toolchain\msvc8sp1\VC\bin\cl.exe')) {
        throw 'Run Setup-Project.ps1 to fetch the x86 baseline compiler.'
    }
    $sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' -and (Test-Path (Join-Path $_.FullName 'x64\mt.exe')) } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
    $requests = Join-Path $PSScriptRoot "build\$Architecture\_Build\requests"
    $logs = Join-Path $PSScriptRoot "build\$Architecture\_Build\logs"
    New-Item -ItemType Directory -Force $requests,$logs | Out-Null
    $lockPath = Join-Path $PSScriptRoot "build\$Architecture\_Build\.build.lock"
    try { $buildLock = [IO.File]::Open($lockPath,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None) }
    catch { throw "Another $Architecture build is using this output directory." }
    $requestPath = Join-Path $requests ([guid]::NewGuid().ToString('N') + '.json')
    $log = Join-Path $logs ("{0}-{1}-{2}.log" -f $Architecture,$Configuration,(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    @{
        architecture=$Architecture; configuration=$Configuration; jobs=$Jobs;
        targets=@($Target); options=@($BuildOption); rebuild=[bool]$Rebuild; keep_going=[bool]$KeepGoing
    } | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $requestPath -Encoding UTF8
    $names = @('OPENVSRO_VSROOT','OPENVSRO_MSVC_VERSION','OPENVSRO_MT_DIR')
    $saved = @{}
    foreach ($name in $names) { $saved[$name] = [Environment]::GetEnvironmentVariable($name,'Process') }
    try {
        $env:OPENVSRO_VSROOT = $vsRoot
        if ($msvc) { $env:OPENVSRO_MSVC_VERSION = $msvc.Name }
        if ($sdk) { $env:OPENVSRO_MT_DIR = Join-Path $sdk.FullName 'x64' }
        Write-Host "Architecture: $Architecture | Configuration: $Configuration | Targets: $($Target -join ', ')"
        Write-Host "Artifacts: $PSScriptRoot\build\$Architecture"
        $ErrorActionPreference = 'Continue'
        & "$PSScriptRoot\project\build_env.cmd" $Architecture $requestPath 2>&1 | Tee-Object -FilePath $log
        $result = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = 'Stop'
        foreach ($name in $names) { [Environment]::SetEnvironmentVariable($name,$saved[$name],'Process') }
        Remove-Item -LiteralPath $requestPath -Force
    }
    Write-Host "Build log: $log"
    if ($result) {
        Write-Host "BUILD FAILED ($result). See the compiler error above and build\$Architecture\_Build\reports." -ForegroundColor Red
        exit $result
    }
} finally {
    if ($null -ne $buildLock) { $buildLock.Dispose() }
    Pop-Location
}
