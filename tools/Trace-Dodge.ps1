# Development-only diagnostic. Run from a native x64 PowerShell.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [Parameter(Mandatory)][string]$DebuggerPath,
    [switch]$Attach
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitProcess) { throw 'Use x64 PowerShell.' }
$expected = 'CF9F6DC384EDCF35C20647A912745DDB8ADB5BA65953E329C24E89DD9C4381AA'
$game = (Resolve-Path -LiteralPath (Join-Path $GameRoot 'Bin\Win64\KingdomCome.exe')).Path
$dll = (Resolve-Path -LiteralPath (Join-Path $GameRoot 'Bin\Win64\WHGame.dll')).Path
$debugger = (Resolve-Path -LiteralPath $DebuggerPath).Path
if ([IO.Path]::GetFileName($debugger) -ne 'cdb.exe') { throw 'Specify Microsoft x64 cdb.exe.' }
$signature = Get-AuthenticodeSignature -LiteralPath $debugger
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft') {
    throw 'The debugger must have a valid Microsoft signature.'
}
if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $expected) {
    throw 'Unsupported WHGame.dll fingerprint. No attachment attempted.'
}
$targets = @(Get-Process -Name KingdomCome -ErrorAction SilentlyContinue)
if ($targets.Count -ne 1) { throw 'Exactly one KCD1 game process must be running.' }
$target = $targets[0]
if ($target.Path -ine $game) { throw 'Running process does not match the specified KCD1 installation.' }
$module = @($target.Modules | Where-Object ModuleName -ieq 'WHGame.dll')
if ($module.Count -ne 1 -or $module[0].FileName -ine $dll) {
    throw 'Loaded WHGame.dll does not match the verified installation.'
}
Write-Host ("Validated KCD1 process {0}, loaded WHGame.dll at 0x{1:X}." -f $target.Id, $module[0].BaseAddress.ToInt64())
if (-not $Attach) { Write-Host 'Preflight only. Explicit -Attach is required.'; return }
$commandFile = Join-Path $PSScriptRoot 'Trace-Dodge.cdb'
$out = Join-Path (Split-Path -Parent $PSScriptRoot) 'output'
[void](New-Item -ItemType Directory -Path $out -Force)
$log = Join-Path $out ('backstep-trace-' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ') + '.log')
Write-Host "Trace: $log. To finish, break into CDB, then bc * and qd."
# -pd keeps the game running on debugger exit. Do not force-kill the debugger.
& $debugger -pd -p $target.Id -cf $commandFile -logo $log
if ($LASTEXITCODE -ne 0) { throw "CDB exited with code $LASTEXITCODE." }
