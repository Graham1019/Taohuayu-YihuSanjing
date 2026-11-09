[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/windows-x64',
    [string]$Python = 'python',
    [string]$CMake = 'C:/Qt/Tools/CMake_64/bin/cmake.exe'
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
    $build = [IO.Path]::GetFullPath((Join-Path $repo $BuildDirectory))
    & $CMake --build $build --config Release --parallel 4 -- /nodeReuse:false
    if ($LASTEXITCODE -ne 0) { throw 'BUILD FAILED' }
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
