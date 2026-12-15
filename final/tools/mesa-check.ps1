# Only for the disposable CI runner. Never put Mesa or its dependencies in the hand-in.
param([string]$Build='build-win')
$ErrorActionPreference='Stop'
$mesa=Join-Path $env:RUNNER_TEMP 'mesa'
$archive=Join-Path $env:RUNNER_TEMP 'llvmpipe.7z'
Invoke-WebRequest -Uri 'https://github.com/pal1000/mesa-dist-win/releases/download/26.3.1/mesa3d-26.3.1-release-msvc.7z' -OutFile $archive -MaximumRetryCount 2
if((Get-FileHash $archive -Algorithm SHA256).Hash -ne '64e84cf13d67dd354640bf443ed0445e6a83afd06a5729f0750b3744d633b3f1'){ throw 'Unexpected Mesa archive hash' }
7z x $archive "-o$mesa" -y
if ($LASTEXITCODE -ne 0) { throw 'Mesa extraction failed' }
$gl = Get-ChildItem $mesa -File -Filter opengl32.dll -Recurse | Where-Object { $_.DirectoryName -match 'x64' } | Select-Object -First 1
if(!$gl){throw "Mesa x64 not found"}
$folder=Join-Path $env:RUNNER_TEMP '林间 测试 OpenGL'
Expand-Archive "$Build/Release_Windows_x64.zip" -DestinationPath $folder
Copy-Item "$($gl.DirectoryName)/*.dll" -Destination $folder
Get-ChildItem $folder
$env:GALLIUM_DRIVER='llvmpipe'
$env:LIBGL_ALWAYS_SOFTWARE='1'
$cwd=(Resolve-Path $Build).Path
function Run-Preview([string]$Tag,[string]$Options) {
    $p=Start-Process -FilePath "$folder/CGFinalProject.exe" -WorkingDirectory $cwd -ArgumentList $Options -PassThru -Wait -RedirectStandardOutput "$cwd/mesa-$Tag-out.txt" -RedirectStandardError "$cwd/mesa-$Tag-error.txt"
    Get-Content "$cwd/mesa-$Tag-out.txt", "$cwd/mesa-$Tag-error.txt"
    if($p.ExitCode -ne 0){throw "Graphics test failed $($p.ExitCode)"}
}
Run-Preview 'frames' '--hidden --eco --width 800 --height 450 --no-vsync --snapshots frames --log mesa.csv'
if ((Get-ChildItem "$Build/frames" -Filter '*.ppm').Count -lt 52){throw 'Missing Windows render probes'}
foreach ($shot in @('entrance','waterline','inside','stairs','elder','flower','leaf','groove','backlight','summer','lotus','autumn','winter','winter-eave')) {
    if ((Get-Item "$Build/frames/$shot.ppm").Length -lt 1080000) {throw "Incomplete $shot"}
}
if (-not (Select-String "$Build/mesa.csv.txt" -Pattern 'llvmpipe' -Quiet)){throw 'Unrecognised test renderer'}
Run-Preview 'default' '--hidden --seconds 3 --log win-default.csv'
if (!(Select-String "$Build/win-default.csv.txt" -Pattern '^trees=8$' -Quiet)) {throw 'Unexpected default tree count'}
if (!(Select-String "$Build/win-default.csv.txt" -Pattern '^scene=island$' -Quiet)) {throw 'Unexpected layout'}
Run-Preview 'range' '--trees 64 --hidden --eco --width 640 --height 360 --no-vsync --case wide --seconds 4 --log win-range.csv'
Run-Preview 'wind' '--hidden --eco --width 640 --height 360 --no-vsync --case wind --seconds 12 --log win-wind.csv'
$peak = (Import-Csv "$Build/win-wind.csv" | Measure-Object -Property flying -Maximum).Maximum
$lake = Import-Csv "$Build/mesa.csv"
if (($lake | Measure-Object -Property mirror_draws -Maximum).Maximum -le 0 -or
    ($lake | Measure-Object -Property water_faces -Maximum).Maximum -le 0 -or
    ($lake | Measure-Object -Property flakes -Maximum).Maximum -le 0) {throw 'No lake, reflection or snow'}
if($peak -le 0){throw 'No airborne petals in software test'}
Write-Output "Peak airborne $peak. Software GL only, no native GPU or human acceptance implied."
& "$PSScriptRoot/window-check.ps1" -Executable "$folder/CGFinalProject.exe" -WorkingFolder $cwd
