param(
    [string]$Architecture = 'x64',
    [string[]]$Target = @('servers','gameserver'),
    [switch]$Release,
    [int]$Jobs = 8
)
& "$PSScriptRoot\project\build.ps1" @PSBoundParameters
exit $LASTEXITCODE
