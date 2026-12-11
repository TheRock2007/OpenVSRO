param([string]$Action = 'Check')
& "$PSScriptRoot\project\upstream.ps1" @PSBoundParameters
exit $LASTEXITCODE
