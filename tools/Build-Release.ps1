[CmdletBinding()]
param(
  [Parameter(Mandatory)][string]$GameRoot,
  [string]$LoaderArchive,
  [string]$VcVars='C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat',
  [switch]$Diagnostics
)
$ErrorActionPreference='Stop'
if(!$Diagnostics -and [string]::IsNullOrWhiteSpace($LoaderArchive)){throw 'Supply the verified Ultimate ASI Loader v10.1.4 x64 ZIP via -LoaderArchive.'}
$root=Split-Path -Parent $PSScriptRoot
$VcVars=(Resolve-Path -LiteralPath $VcVars).Path
$out=Join-Path $root 'output'
if($Diagnostics){$out=Join-Path $out 'diagnostics'}else{$out=Join-Path $out 'production'}
[void](New-Item -ItemType Directory -Path $out -Force)
$define=if($Diagnostics){'/DMANUAL_DODGING_DIAGNOSTICS'}else{''}
Push-Location $out
try {
    $tests=Join-Path $root 'tests\input_router.cpp'
    $source=Join-Path $root 'source\native\dodge_native.cpp'
    cmd.exe /d /c ('call "'+$VcVars+'" >nul && cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MT "'+$tests+'" /Fe:input_router_tests.exe && input_router_tests.exe && cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MT /LD '+$define+' "'+$source+'" /link /OUT:manual_dodging.asi bcrypt.lib user32.lib')
    if($LASTEXITCODE -ne 0){throw 'Native build or tests failed.'}
    python (Join-Path $root 'tools\Build-DirectionalTuning.py') $GameRoot (Join-Path $out 'manualdodging.pak')
    if($LASTEXITCODE -ne 0){throw 'Directional patch build failed.'}
    python (Join-Path $root 'tools\Build-PerkLocalization.py') $GameRoot (Join-Path $out 'Localization')
    if($LASTEXITCODE -ne 0){throw 'Perk localization failed.'}
    if(!$Diagnostics){
        python (Join-Path $root 'tools\Package-Release.py') $LoaderArchive $out
        if($LASTEXITCODE -ne 0){throw 'Release packaging failed.'}
    }else{Write-Output 'Diagnostics build only; no release ZIP generated.'}
}finally{Pop-Location}
