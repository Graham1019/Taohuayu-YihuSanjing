[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/windows-hw2-x64',
    [string]$Python = 'python',
    [string]$CMake = 'cmake'
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
try {
    $vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
    $vs = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'VS2022 C++ tools not found' }
    $tool = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt").Trim()
    $redist = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCRedistVersion.default.txt").Trim()
    $crt = "$vs/VC/Redist/MSVC/$redist/x64/Microsoft.VC143.CRT"
    $dumpbin = "$vs/VC/Tools/MSVC/$tool/bin/Hostx64/x64/dumpbin.exe"
    $build = if ([IO.Path]::IsPathRooted($BuildDirectory)) { $BuildDirectory } else { Join-Path $repo $BuildDirectory }
    $build = (Resolve-Path -LiteralPath $build).Path
    & $CMake --build $build --config Release --parallel 4 -- /nodeReuse:false
    if ($LASTEXITCODE -ne 0) { throw 'BUILD FAILED' }
    $ctest = Join-Path (Split-Path (Get-Command $CMake).Source) 'ctest.exe'
    & $ctest --test-dir $build -C Release --output-on-failure --no-tests=error --output-log "$build/ctest.log"
    if ($LASTEXITCODE -ne 0) { throw 'HW2 CTest failed' }
    foreach ($name in @('msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')) {
        $file = Get-Item "$crt/$name"
        $signature = Get-AuthenticodeSignature $file.FullName
        if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') {
            throw "Invalid Microsoft signature: $name"
        }
        $version = $file.VersionInfo
        $toolVersion = [version]$tool
        if ($version.FileMajorPart -ne $toolVersion.Major -or $version.FileMinorPart -lt $toolVersion.Minor) {
            throw "CRT/toolset version mismatch: $name"
        }
        Write-Output "CRT SOURCE PASS: $($file.FullName) version=$($version.FileVersion)"
    }
    & $Python "$PSScriptRoot/windows_package.py" --repo $repo --build $build --crt $crt --dumpbin $dumpbin
    if ($LASTEXITCODE -ne 0) { throw 'PACKAGE FAILED (no new accepted ZIP)' }
} catch {
    Write-Error "FAILED: $_"
    exit 1
}
