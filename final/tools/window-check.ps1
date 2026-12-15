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
$exeOptions='--eco --width 640 --height 360 --album photos --log win-input.csv --seconds 110 --no-vsync'
$p=Start-Process -FilePath $Executable -WorkingDirectory $WorkingFolder -ArgumentList $exeOptions -PassThru -RedirectStandardOutput "$WorkingFolder/win-input-out.txt" -RedirectStandardError "$WorkingFolder/win-input-error.txt"
$elapsed=[Diagnostics.Stopwatch]::StartNew()
do {
    Start-Sleep -Milliseconds 250
    $p.Refresh()
    if($p.HasExited -or $elapsed.Elapsed.TotalSeconds -gt 25){throw "Windows loop did not reach startup"}
} until ($p.MainWindowHandle -ne 0 -and (Test-Path "$log.txt"))
$handle=$p.MainWindowHandle
function Send-TestEvent([uint32]$Type,[long]$Word,[long]$Param) {
    [GroveWindow]::Post($handle,$p.Id,$Type,$Word,$Param)
}
# B, 6, P, P, 3, T, T, 2, W and a wheel tick via the GLFW Win32 window procedure.
foreach($k in @(66,54,80,80,51,84,84,50,87)){
    Send-TestEvent 0x0100 $k 1
    Start-Sleep -Milliseconds 360
    Send-TestEvent 0x0101 $k 3221225473
}
Send-TestEvent 0x020a (120 -shl 16) 0
$mid=(180 -shl 16) + 320
Send-TestEvent 0x0201 1 $mid
foreach($x in 1..5){
    Send-TestEvent 0x0200 1 ($mid+$x*6)
    Start-Sleep -Milliseconds 90
}
Send-TestEvent 0x0202 0 ($mid+30)
Send-TestEvent 0x0204 2 $mid
foreach($x in 1..25){
    Send-TestEvent 0x0200 2 ($mid+40+($x%4)*14)
    Start-Sleep -Milliseconds 130
}
Send-TestEvent 0x0205 0 $mid
Start-Sleep -Milliseconds 700
# J, I, F and four environment selectors, photography, tour, takeover and reset.
foreach($k in @(74,73,70,117,118,119,116,67,88,115,87,49,66)){
    Send-TestEvent 0x0100 $k 1
    Start-Sleep -Milliseconds 830
    Send-TestEvent 0x0101 $k 3221225473
}
Start-Sleep -Milliseconds 1000
Send-TestEvent 0x0010 0 0
if(!$p.WaitForExit(20000) -or $p.ExitCode -ne 0){ throw 'Window did not close cleanly' }
Get-Content "$WorkingFolder/win-input-out.txt", "$WorkingFolder/win-input-error.txt", "$log.events"
foreach($s in @('bloom','key 80','key 84','key 87','wheel','button 0 1','wind capture','wind release','key 74','key 73','key 70','season 1','season 2','season 3','season 0','tour start','tour takeover','photo ')){
    if(!(Select-String -Path "$log.events" -Pattern $s -SimpleMatch -Quiet)){throw "Missing GLFW event $s"}
}
$stats=Import-Csv $log
if (![bool]($stats | Where-Object {[double]$_.bloom_s -gt 0} | Select-Object -First 1)){throw 'No bloom advance'}
if(!(Get-ChildItem "$WorkingFolder/photos" -Filter '*.png')){throw 'Missing screenshot'}
if(!(Get-ChildItem "$WorkingFolder/photos" -Filter '*.json')){throw 'Missing lens metadata'}
Write-Output "Win32 message exercise completed on the application window. Software GL only."
