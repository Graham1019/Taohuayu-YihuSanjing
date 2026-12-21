# Optional Windows UI smoke test on the disposable runner. Restrict messages to our
# own test process. No global keyboard, mouse injection or graphics driver changes.
param([Parameter(Mandatory)][string]$Executable, [Parameter(Mandatory)][string]$WorkingFolder)
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class GroveWindow {
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr handle,out uint process);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] private static extern bool PostMessage(IntPtr handle,uint msg,IntPtr w,IntPtr l);
    public static void Post(IntPtr h, int expected, uint type, long w, long l) {
        uint actual;
        if (h==IntPtr.Zero || GetWindowThreadProcessId(h,out actual)==0 || actual!=expected)
            throw new InvalidOperationException("Test window does not belong to the expected child.");
        if (!PostMessage(h,type,new IntPtr(w),new IntPtr(l))) throw new InvalidOperationException("Could not queue test input.");
    }
}
'@
$log="$WorkingFolder/win-input.csv"
$exeOptions='--eco --width 640 --height 360 --album photos --log win-input.csv --seconds 450 --no-vsync'
$p=Start-Process -FilePath $Executable -WorkingDirectory $WorkingFolder -ArgumentList $exeOptions -PassThru -RedirectStandardOutput "$WorkingFolder/win-input-out.txt" -RedirectStandardError "$WorkingFolder/win-input-error.txt"
# The window is shown before the driver primes the island and lake pipelines.
# On llvmpipe this can take over a minute. The viewer starts its --seconds
# clock only after Meter writes the launch metadata, so time input separately.
$startup=[Diagnostics.Stopwatch]::StartNew()
do {
    Start-Sleep -Milliseconds 250
    $p.Refresh()
    if($p.HasExited){
        Get-Content "$WorkingFolder/win-input-out.txt", "$WorkingFolder/win-input-error.txt"
        throw "Viewer exited before startup with code $($p.ExitCode)"
    }
    if($startup.Elapsed.TotalSeconds -gt 240){
        $p.Kill()
        $p.WaitForExit()
        Get-Content "$WorkingFolder/win-input-out.txt", "$WorkingFolder/win-input-error.txt"
        throw 'Timed out waiting for the viewer window and launch metadata after 240 seconds'
    }
} until ($p.MainWindowHandle -ne 0 -and (Test-Path "$log.txt") -and
         (Select-String -LiteralPath "$log.txt" -Pattern '^boot_ms=' -Quiet))
$handle=$p.MainWindowHandle
$elapsed=[Diagnostics.Stopwatch]::StartNew()
Write-Output ("Viewer ready in {0:N1} s. Starting Win32 input checks." -f $startup.Elapsed.TotalSeconds)
function Send-TestEvent([uint32]$Type,[long]$Word,[long]$Param) {
    [GroveWindow]::Post($handle,$p.Id,$Type,$Word,$Param)
}
# A single llvmpipe frame can take seconds. X produces a PNG followed by
# a lens record at the actual draw. Wait for that record before the next cue.
$ledger="$WorkingFolder/win-checkpoints.txt"
$references=Import-Csv "$WorkingFolder/mesa-cameras.csv"
Set-Content $ledger 'Win32 software window checkpoints'
function Save-GroveCheckpoint([string]$Label,[int[]]$Keys=@()) {
    $album="$WorkingFolder/photos"
    $seen=@(Get-ChildItem $album -Filter '*.json' -File -ErrorAction SilentlyContinue | ForEach-Object { $_.Name })
    foreach($k in ($Keys + 88)){
        Send-TestEvent 0x0100 $k 1
        Send-TestEvent 0x0101 $k 3221225473
    }
    $start=$elapsed.Elapsed.TotalSeconds
    do {
        Start-Sleep -Milliseconds 80
        if($p.HasExited -or $elapsed.Elapsed.TotalSeconds -gt 425 -or ($elapsed.Elapsed.TotalSeconds - $start) -gt 28){
            throw "Missing completed frame at $Label"
        }
        $photo=Get-ChildItem $album -Filter '*.json' -File -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -notin $seen -and $_.Length -gt 0 } | Select-Object -First 1
    } until ($null -ne $photo)
    $meta=Get-Content -LiteralPath $photo.FullName -Raw | ConvertFrom-Json
    if ((Get-Item "$album/$($photo.BaseName).png").Length -lt 1024 -or $meta.size.Count -ne 2){throw "Incomplete $Label"}
    Add-Content $ledger "$Label -> $($photo.Name)"
    return $meta
}
function Invoke-StoneClick([int]$X,[int]$Y,[int]$Visit) {
    # The motion and both button edges are queued to this HWND only.
    $pixel=($Y -shl 16) + $X
    Send-TestEvent 0x0200 0 ($pixel-1)
    Send-TestEvent 0x0200 0 $pixel
    Send-TestEvent 0x0201 1 $pixel
    Send-TestEvent 0x0202 0 $pixel
    $start=$elapsed.Elapsed.TotalSeconds
    do {
        Start-Sleep -Milliseconds 120
        if($p.HasExited -or $elapsed.Elapsed.TotalSeconds - $start -gt 115){
            Get-Content "$log.events"
            throw "No stable target after WM_LBUTTONUP, trip $Visit"
        }
    } until (Select-String -Path "$log.events" -SimpleMatch "passage $Visit settled" -Quiet)
}
try {
# L cycles 0 (daylight), 1 (stone), 2 (flower), 3 (leaf). Restore P and T.
$stone=Save-GroveCheckpoint stone @(66,54,76,80)
$petal=Save-GroveCheckpoint petal @(80,51,76,84)
$leaf=Save-GroveCheckpoint leaf @(84,52,76)
$grove=Save-GroveCheckpoint grove @(50,76)
if($stone.pigment -or !$petal.pigment -or $petal.transmission -or !$leaf.transmission){throw 'P/T material toggles failed'}
$lit=@{letters=$stone;backlight=$petal;'leaf-light'=$leaf;tree=$grove}
foreach($name in $lit.Keys){
    $shot=$references | Where-Object { $_.label -eq $name }
    if([math]::Abs($lit[$name].vertical_fov_degrees - [double]$shot.vertical_fov_deg) -gt .001){throw "Wrong lens for $name"}
    $i=0
    foreach($axis in 'sun_x','sun_y','sun_z'){
        if([math]::Abs($lit[$name].sun[$i] - [double]$shot.$axis) -gt .001){throw "Wrong key light for $name"}
        $i++
    }
}
Send-TestEvent 0x020a (120 -shl 16) 0
$zoom=Save-GroveCheckpoint wheel
Send-TestEvent 0x0100 87 1
$walk=Save-GroveCheckpoint forward
Send-TestEvent 0x0101 87 3221225473
if($zoom.eye_m[2] -ge $grove.eye_m[2] -or $walk.eye_m[2] -ge $zoom.eye_m[2]){throw 'Wheel or W failed to advance view 2'}
$mid=(180 -shl 16) + 320
Send-TestEvent 0x0200 0 $mid
Send-TestEvent 0x0201 1 $mid
foreach($x in 1..5){
    Send-TestEvent 0x0200 1 ($mid+$x*6)
    Start-Sleep -Milliseconds 90
}
Send-TestEvent 0x0202 0 ($mid+30)
$turn=Save-GroveCheckpoint turn
# Posting client coordinates does not position the OS cursor. GLFW may
# cancel the gesture on WM_MOUSELEAVE. Report the observed angle separately.
$rotated=($turn.forward[0] -ne $walk.forward[0] -or $turn.forward[1] -ne $walk.forward[1])
Add-Content $ledger "left_drag_changed_view=$rotated"
if(!$rotated){Write-Warning 'Left messages sent, no view change measured. Check with a physical pointer.'}
Send-TestEvent 0x0204 2 $mid
Send-TestEvent 0x0200 2 ($mid+16)
Send-TestEvent 0x0200 2 ($mid+31)
foreach($x in 1..25){
    Send-TestEvent 0x0200 2 ($mid+40+($x%4)*14)
    Start-Sleep -Milliseconds 130
}
Send-TestEvent 0x0205 0 $mid
Start-Sleep -Milliseconds 700
# J, I and F. Each season key must change the rendered blend, even when
# the software renderer only advances the simulation by 0.1 s per frame.
$stairs=Save-GroveCheckpoint stairs @(74)
$inside=Save-GroveCheckpoint inside @(73)
$rest=Save-GroveCheckpoint rest @(70)
if($stairs.eye_m[1] -ge $inside.eye_m[1] -or $inside.eye_m[1] -lt 6){throw 'J/I did not reach the pavilion'}
foreach($i in 1,2,3){
    $season=Save-GroveCheckpoint "season-$i" @(116 + $i)
    if($season.season_weights[$i] -le 0 -or $season.season_weights[$i] -ge 1){throw "No live season blend $i"}
}
$spring=Save-GroveCheckpoint spring @(116)
$focus=Save-GroveCheckpoint focus @(67)
if($focus.season_weights[0] -le $spring.season_weights[0] -or $focus.focus_m -le 0){throw 'Spring return or centre focus failed'}
$tour=Save-GroveCheckpoint tour @(115)
$back=Save-GroveCheckpoint takeover @(87,49,66)
if($back.bloom_s -lt 0 -or [math]::Abs($back.eye_m[2]-69) -gt .01){throw 'Did not restore island view and bloom'}
$high=Save-GroveCheckpoint high @(75)
$eco=Save-GroveCheckpoint eco @(75)
if($high.eco -or !$eco.eco -or $eco.samples -ne 0 -or $high.bloom_s -gt $eco.bloom_s){throw 'K lost quality or flower state'}
$shore=Save-GroveCheckpoint shore @(120)
$exitWalk=Save-GroveCheckpoint shore_takeover @(49)
if($shore.eye_m[1] -gt 8 -or [math]::Abs($exitWalk.eye_m[2]-69) -gt .01){throw 'F9 walk takeover failed'}
# Confirm navigation with Win32 events in the live window as well as the
# independent hidden replay. X emits the actual scene name at each stop.
if ($exitWalk.place -ne 'islet'){throw 'The tour returned to the wrong place'}
Invoke-StoneClick 240 180 1
$entrance=Save-GroveCheckpoint valley
if ($entrance.place -ne 'grove' -or $entrance.bloom_s -ge 0){throw 'Wrong first valley arrival'}
Invoke-StoneClick 180 188 2
$returned=Save-GroveCheckpoint island_return
if ($returned.place -ne 'islet' -or [math]::Abs($returned.eye_m[2]-$exitWalk.eye_m[2]) -gt .01) {throw 'Island camera was lost'}
Start-Sleep -Milliseconds 1000
if($p.HasExited){throw 'Application exited before WM_CLOSE'}
} finally {
    if(!$p.HasExited){Send-TestEvent 0x0010 0 0}
    if(!$p.WaitForExit(20000) -or $p.ExitCode -ne 0){ throw 'Window did not close cleanly' }
}
Get-Content "$WorkingFolder/win-input-out.txt", "$WorkingFolder/win-input-error.txt", "$log.events", $ledger
foreach($s in @('bloom','key 80','key 84','key 87','wheel','button 0 1','wind capture','wind release','key 74','key 73','key 70','season 1','season 2','season 3','season 0','tour start','tour takeover','shore walk start','quality full','quality eco','photo ')){
    if(!(Select-String -Path "$log.events" -Pattern $s -SimpleMatch -Quiet)){throw "Missing GLFW event $s"}
}
$stats=Import-Csv $log
if(!(Select-String -Path "$log.events" -Pattern 'button 0 0' -SimpleMatch -Quiet)){throw 'Missing left release'}
if (![bool]($stats | Where-Object {[double]$_.bloom_s -gt 0} | Select-Object -First 1)){throw 'No bloom advance'}
foreach($mode in 0,1,2,3){
    if($stats.camera_mode -notcontains "$mode"){throw "No drawn camera mode $mode"}
    if($stats.inspection_light -notcontains "$mode"){throw "No drawn light $mode"}
}
if(!($stats | Where-Object {
    [double]$_.fov -eq 56 -and [int]$_.mirror_draws -gt 0 -and [int]$_.water_faces -gt 0 -and
    ([math]::Abs([double]$_.wind_x) + [math]::Abs([double]$_.wind_z)) -gt .001
})){throw 'No wind in the drawn grove view with active lake and reflection'}
if(!(Get-ChildItem "$WorkingFolder/photos" -Filter '*.png')){throw 'Missing screenshot'}
if(!(Get-ChildItem "$WorkingFolder/photos" -Filter '*.json')){throw 'Missing lens metadata'}
Write-Output "Win32 message exercise completed on the application window. Software GL only."
