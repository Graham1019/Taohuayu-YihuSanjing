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
if ((Get-ChildItem "$Build/frames" -Filter '*.ppm').Count -lt 53){throw 'Missing Windows render probes'}
foreach ($shot in @('entrance','waterline','inside','stairs','elder','flower','leaf','groove','backlight','summer','lotus','autumn','winter','winter-eave')) {
    if ((Get-Item "$Build/frames/$shot.ppm").Length -lt 1080000) {throw "Incomplete $shot"}
}
if (-not (Select-String "$Build/mesa.csv.txt" -Pattern 'llvmpipe' -Quiet)){throw 'Unrecognised test renderer'}
# Keep the lens records with the existing mesa* artifacts. Compare images from
# this process only, never against a baked image or another driver's hashes.
Copy-Item "$cwd/frames/cameras.csv" "$cwd/mesa-cameras.csv"
@'
import csv, math, statistics, sys
from pathlib import Path
root = Path(sys.argv[1])
def read(path):
    with (root/path).open(newline='') as f:
        return list(csv.DictReader(f))
def check(ok, label):
    if not ok: raise ValueError(label)
rows, frames = read('mesa-cameras.csv'), read('mesa.csv')
views = {r['label']: r for r in rows}
check(len(rows) == len(views) == len(frames) >= 53, 'Missing or duplicate lens record')
for r, f in zip(rows, frames):
    name = r['label']
    check((root/'frames'/(name+'.ppm')).stat().st_size >= 3*int(r['width'])*int(r['height']), name)
    for key in ('spring','summer','autumn','winter','pigment','transmission','eye_x','eye_y','eye_z'):
        check(abs(float(r[key])-float(f[key])) < .0001, name+' '+key)
    check(r['inspection']==f['inspection_light'] and int(f['mirror_draws']) and int(f['water_faces']), name)
    if name=='egrets':
        check(f['camera_mode']=='0' and abs(float(f['fov'])-42)<.01 and int(f['flight_bytes'])>0, name)
check('egrets' in views, 'Missing egret close-up')
for i, name in enumerate(('entrance','summer','autumn','winter')):
    r = views[name]
    check([float(r[k]) for k in ('spring','summer','autumn','winter')]==[int(j==i) for j in range(4)], name)
    check(r['inspection']=='0', name+' seasonal light overridden')
for name, light, pigment, transmission in (('letters',1,1,1),('groove',1,0,1),('backlight',2,1,1),
                                           ('opaque',2,1,0),('leaf-light',3,1,1)):
    check(tuple(int(views[name][k]) for k in ('inspection','pigment','transmission'))==(light,pigment,transmission),name)
# A shallow, unobstructed part of the pond just right of the lotus.
# If the mirror clip survives into the main view, this patch has no
# submerged stone, only smooth teal water. Use a broad detail threshold
# instead of a vendor-specific image hash.
lens = views['lotus-detail']
w,h = int(lens['width']),int(lens['height'])
pond = (root/'frames/lotus-detail.ppm').read_bytes().split(b'\n',3)[3]
bed = [pond[3*(y*w+x)+1] for y in range(round(.40*h),round(.68*h))
       for x in range(round(.638*w),round(.852*w))]
deviation = statistics.pstdev(bed)
print(f'Pond bed green channel standard deviation {deviation:.3f}')
check(deviation>3.5, 'Submerged bed missing in the main view')
def sample(name):
    data=(root/'frames'/(name+'.ppm')).read_bytes().split(b'\n',3)[3]
    return data[::37]
for a,b in (('entrance','summer'),('entrance','autumn'),('entrance','winter'),('letters','groove'),
            ('backlight','opaque'),('leaf','leaf-light'),('flower-bud','flower-half'),('flower-half','flower')):
    same='eye_x eye_y eye_z forward_x forward_y forward_z vertical_fov_deg sim_s'
    if a in ('letters','backlight'): same+=' sun_x sun_y sun_z exposure bloom_s'
    check(all(math.isclose(float(views[a][k]),float(views[b][k]),abs_tol=.0001) for k in same.split()), a+' camera mismatch')
    x,y=sample(a),sample(b)
    delta=sum(abs(u-v)>4 for u,v in zip(x,y))/len(x)
    check(delta>.01, a+' and '+b+' show no material change')
    print(f'{a} vs {b}, sampled channels differing by >4: {delta:.2%}')
'@ | python - "$cwd"
if ($LASTEXITCODE -ne 0) {throw 'Missing or mismatched island render evidence'}
Run-Preview 'default' '--hidden --seconds 3 --log win-default.csv'
if (!(Select-String "$Build/win-default.csv.txt" -Pattern '^trees=8$' -Quiet)) {throw 'Unexpected default tree count'}
if (!(Select-String "$Build/win-default.csv.txt" -Pattern '^scene=island$' -Quiet)) {throw 'Unexpected layout'}
Run-Preview 'range' '--trees 64 --hidden --eco --width 640 --height 360 --no-vsync --case wide --seconds 4 --log win-range.csv'
if (!(Import-Csv "$Build/win-range.csv" | Where-Object { $_.trees -eq '64' -and $_.water_faces -eq '0' })) {throw 'Missing separate 64-tree range'}
Run-Preview 'wind' '--hidden --eco --width 640 --height 360 --no-vsync --case wind --seconds 12 --log win-wind.csv'
$peak = (Import-Csv "$Build/win-wind.csv" | Measure-Object -Property flying -Maximum).Maximum
$lake = Import-Csv "$Build/mesa.csv"
if (($lake | Measure-Object -Property mirror_draws -Maximum).Maximum -le 0 -or
    ($lake | Measure-Object -Property water_faces -Maximum).Maximum -le 0 -or
    ($lake | Measure-Object -Property flakes -Maximum).Maximum -le 0) {throw 'No lake, reflection or snow'}
if($peak -le 0){throw 'No airborne petals in software test'}
Write-Output "Peak airborne $peak. Software GL only, no native GPU or human acceptance implied."
& "$PSScriptRoot/window-check.ps1" -Executable "$folder/CGFinalProject.exe" -WorkingFolder $cwd

# Use the very same extracted binary and event handlers for a bidirectional
# winter trip. Wait for a new stable presentation rather than guessing the
# frame rate of the software renderer. Do not use these timings as GPU data.
Copy-Item "$PSScriptRoot/../tests/portal-input.txt" "$cwd/win-portal.txt"
Run-Preview 'portal' '--hidden --eco --width 896 --height 504 --no-vsync --season 3 --replay win-portal.txt --show-pointer --seconds 340 --log win-portal.csv --stills portal'
$visits = Import-Csv "$cwd/win-portal.csv"
$epochs = ($visits | Select-Object -ExpandProperty epoch -Unique) -join ','
if ($epochs -ne '1,2,3' -or $visits[-1].world -ne '0' -or [double]$visits[-1].winter -lt 0.999) {throw "Bad round trip $epochs"}
if (!($visits | Where-Object { $_.world -eq '1' -and $_.trees -eq '24' -and $_.water_faces -eq '0' })) {throw 'Did not render the 24-tree valley'}
$portal = Get-Content "$cwd/win-portal.csv.events"
foreach ($phase in @('accepted from','commit_ms','first response swap','first target swap','settled')) {
    if (@($portal | Where-Object { $_ -match "passage [12] $phase" }).Count -ne 2){throw "Wrong portal count $phase"}
}
foreach ($id in 1..3) {
    if ((Get-Item "$cwd/portal/$id.ppm").Length -lt 1354752) { throw 'Missing portal image' }
    $place=if ($id -eq 2){'grove'}else{'islet'}
    if(!($portal -match "still $id world $place amount \S+ hit 1\.0+ mist -1")) {throw "No real stone hit $id"}
}
if(@(Select-String -Path "$cwd/win-input.csv.events" -Pattern 'passage \d+ accepted').Count -ne 2) {throw 'Unexpected portal count in native input regression'}
Write-Output 'Round trip and Chinese labels captured. Windows llvmpipe, synthetic input only.'
