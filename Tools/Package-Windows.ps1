param([Parameter(Mandatory=$true)][string]$EngineRoot,[string]$Output)
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '..')).FullName
$proj=Join-Path $root 'StackGame.uproject'
$ubt=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$uat=Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
foreach($p in @($proj,$ubt,$uat)){if(!(Test-Path -LiteralPath $p)){throw "Not found: $p"}}
if(!$Output){$Output=Join-Path $root 'Build'}
& $ubt StackGameEditor Win64 Development "-Project=$proj" -WaitMutex
if($LASTEXITCODE){throw "UBT failed: $LASTEXITCODE"}
& $uat BuildCookRun "-project=$proj" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$Output" -utf8output "-AdditionalCookerOptions=-SkipZenStore -DDC=(ProjectPak,EnginePak=InstalledEnginePak,Local) -LocalDataCachePath=$($root.Replace('\','/'))/DerivedDataCache"
if($LASTEXITCODE){throw "UAT failed: $LASTEXITCODE"}
