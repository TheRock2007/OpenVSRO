[CmdletBinding()]
param(
    [string]$Message,
    [string[]]$Paths,
    [switch]$PushOnly
)
. "$PSScriptRoot\common.ps1"
Assert-Development
$origin = Invoke-Git remote get-url --push origin
if ($origin -notmatch '^https://github\.com/TheRock2007/OpenVSRO(?:\.git)?/?$') {
    throw "Unexpected push destination: $origin"
}
foreach ($state in @('MERGE_HEAD','CHERRY_PICK_HEAD','rebase-merge','rebase-apply')) {
    $path = Invoke-Git rev-parse --git-path $state
    if (-not [IO.Path]::IsPathRooted($path)) { $path = Join-Path $script:RepoRoot $path }
    if (Test-Path -LiteralPath $path) { throw "Finish the pending operation first: $state" }
}
if (-not $PushOnly) {
    if (-not $Message) { $Message = Read-Host 'Commit name' }
    if ([string]::IsNullOrWhiteSpace($Message)) { throw 'A commit name is required.' }
    if (@(Invoke-Git diff --cached --name-only).Count) {
        throw 'The index already contains staged files. Review and commit those first.'
    }
    if (-not $Paths) {
        Invoke-Git status --short
        $selection = Read-Host 'Paths to include, separated with | (example: project|Build-Project.cmd)'
        $Paths = @($selection -split '\|' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    }
    if (-not $Paths) { throw 'Select specific source files or folders.' }
    foreach ($path in $Paths) {
        if ($path -eq '.' -or $path -match '[*?\[\]]|(^|[\\/])\.\.([\\/]|$)|^:') {
            throw "Use explicit repository-relative paths: $path"
        }
        $full = [IO.Path]::GetFullPath((Join-Path $script:RepoRoot $path))
        if (-not $full.StartsWith($script:RepoRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
            throw "Path outside repository: $path"
        }
        Invoke-Git add -- ":(literal)$path"
    }
    $staged = @(Invoke-Git diff --cached --name-only)
    if (-not $staged.Count) { throw 'No staged changes.' }
    foreach ($file in $staged) {
        if ($file -match '(?i)(^|/)(build|logs|private|runtime|node_modules|\.git)(/|$)|\.(cfg|ini|env|bak|mdf|ldf|dmp|key|pem|pfx)$|(^|/)\.env($|\.)') {
            throw "Local configuration or data staged: $file. Review and unstage it."
        }
    }
    Invoke-Git diff --cached --check
    Invoke-Git diff --cached --stat
    Invoke-Git commit -m $Message
}
Invoke-Git fetch origin
# A normal push rejects divergence. No automatic force-push, reset, or remote merge.
Invoke-Git push --set-upstream origin development
