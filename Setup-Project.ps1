[CmdletBinding()]
param([switch]$SkipToolchain, [switch]$IncludeX86Baseline)
. "$PSScriptRoot\project\common.ps1"
$origin = Invoke-Git remote get-url origin
if ($origin -notmatch '^https://github\.com/TheRock2007/OpenVSRO(?:\.git)?/?$') {
    throw 'Clone TheRock2007/OpenVSRO before running this setup.'
}
$remotes = @(Invoke-Git remote)
if ($remotes -notcontains 'upstream') {
    Invoke-Git remote add upstream https://github.com/OpenVSRO/OpenVSRO.git
} elseif ((Invoke-Git remote get-url upstream) -ne 'https://github.com/OpenVSRO/OpenVSRO.git') {
    throw 'Unexpected upstream URL. Inspect git remote -v before continuing.'
}
Invoke-Git remote set-url --push upstream DISABLED
Invoke-Git config user.name TheRock2007
Invoke-Git config user.email TheRock2007@users.noreply.github.com
Invoke-Git config pull.ff only
Invoke-Git config push.default simple
Invoke-Git config fetch.prune true
Invoke-Git config merge.conflictstyle zdiff3
Invoke-Git config rerere.enabled true
if (-not $SkipToolchain) {
    if (-not (Test-Path "$PSScriptRoot\toolchain\ninja\ninja.exe")) {
        & "$PSScriptRoot\toolchain\fetch_ninja.ps1"
    }
    & "$PSScriptRoot\project\setup_dependencies.ps1" -InstallRust
    if ($IncludeX86Baseline) { & "$PSScriptRoot\tools\setup.ps1" }
    & python -B "$PSScriptRoot\tools\gen_ide_projects.py"
    if ($LASTEXITCODE) { throw 'IDE project generation failed.' }
    & python -I -B "$PSScriptRoot\project\runtime.py" --architecture x64
    if ($LASTEXITCODE) { throw 'Private runtime preparation failed.' }
}
Write-Host 'Configured origin/upstream and repository-local Git settings.'
Write-Host 'Work on development. See project/README.md for builds and upstream review.'
