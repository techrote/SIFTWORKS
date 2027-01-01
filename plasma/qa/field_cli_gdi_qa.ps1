# Run from a writable scratch directory, NOT the source directory.
param([Parameter(Mandatory=$true)][string]$ConsoleExe,
      [Parameter(Mandatory=$true)][string]$WitnessExe)
$ErrorActionPreference='Stop'
$cases=[ordered]@{
 gap=@('field spot','regions 1 12 18 34')
 full=@('field plate','layout thirds')
 dark=@('field spot 8 0 0 0 0 0 0 0','regions 2 10 17 23')
 off=@('field off')
 stepped=@('field spot','regions 1 12 18 34','step')
}
function Same($a,$b) {
 if((Get-FileHash -LiteralPath $a).Hash -ne (Get-FileHash -LiteralPath $b).Hash){throw "Changed state: $a vs $b"}
}
foreach($name in $cases.Keys) {
 $commands=@($cases[$name])+@("save $name.sift",'field-projection',"save $name-after.sift",'quit')
 $commands | & $ConsoleExe | Set-Content -Encoding ascii "$name.txt"
 if($LASTEXITCODE -ne 0){throw "Console failed: $name"}
 Same "$name.sift" "$name-after.sift"
 & $WitnessExe "$name.sift" "$name.txt"
 if($LASTEXITCODE -ne 0){throw "Witness failed: $name"}
}
@('field spot','regions 1 12 18 34','save negative-before.sift','regions 1 20 10 30','field-projection extra','save negative-after.sift','field-projection','quit') | & $ConsoleExe | Set-Content -Encoding ascii negative.txt
if($LASTEXITCODE -ne 0){throw 'Negative console execution failed'}
Same negative-before.sift negative-after.sift
$log=Get-Content negative.txt -Raw
if($log -notmatch 'ordered nonoverlapping region intervals' -or $log -notmatch 'field-projection takes no arguments'){throw 'Malformed command not rejected'}
& $WitnessExe negative-after.sift negative.txt
if($LASTEXITCODE -ne 0){throw 'Negative input corrupted valid readout'}
& $WitnessExe gap.sift full.txt
if($LASTEXITCODE -ne 1){throw 'Mismatched transcript not rejected'}
& $WitnessExe gap.sift stepped.txt
if($LASTEXITCODE -ne 1){throw 'Stale accepted-cell ledger not rejected'}
Write-Output 'All six fixtures and two intentional witness failures passed.'
