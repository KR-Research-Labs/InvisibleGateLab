param([int]$Backend=-1,[int]$Device=0,[int]$Seeds=30,[int]$First=900,[string]$Out='local-study')
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot)
if (!(Test-Path build/gate.dll)) { $env:GATE_BUILD = "$PWD/win64" }
if ($Backend -ge 0) { python analysis/validate.py $Device } else { python analysis/validate.py }
if ($LASTEXITCODE) { throw 'Validation' }
python analysis/campaign.py --out $Out --reps $Seeds --backend $Backend --device $Device --seed $First
if ($LASTEXITCODE) { throw 'Campaign' }
python analysis/report.py $Out
if ($LASTEXITCODE) {throw 'Report'}
