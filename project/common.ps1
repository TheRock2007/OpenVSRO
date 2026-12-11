Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$script:RepoRoot = Split-Path $PSScriptRoot -Parent
function Invoke-Git {
    param([Parameter(ValueFromRemainingArguments=$true)][string[]]$Arguments)
    & git -C $script:RepoRoot @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Git failed ($LASTEXITCODE): $($Arguments -join ' ')" }
}
function Assert-Clean {
    $changes = @(Invoke-Git status --porcelain)
    if ($changes.Count) { throw 'Commit or stash local changes before this operation.' }
    foreach ($state in @('MERGE_HEAD', 'CHERRY_PICK_HEAD', 'rebase-merge', 'rebase-apply')) {
        $path = Invoke-Git rev-parse --git-path $state
        if (-not [IO.Path]::IsPathRooted($path)) { $path = Join-Path $script:RepoRoot $path }
        if (Test-Path -LiteralPath $path) { throw "Finish the pending Git operation: $state" }
    }
}
function Assert-Development {
    $branch = Invoke-Git branch --show-current
    if ($branch -ne 'development') { throw 'Switch to development first: git switch development' }
}
