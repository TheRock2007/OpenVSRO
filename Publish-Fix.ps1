param([string]$Message, [string[]]$Paths, [switch]$PushOnly)
& "$PSScriptRoot\project\publish.ps1" @PSBoundParameters
exit $LASTEXITCODE
