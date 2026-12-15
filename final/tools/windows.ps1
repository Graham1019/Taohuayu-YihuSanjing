# Build with Visual Studio 2022 AMD64 tools and static CRT, then test an extracted copy.
param([string]$Build = 'build-win')
$ErrorActionPreference = 'Stop'
function Assert-Exit([string]$Stage) {
    if ($LASTEXITCODE -ne 0) { throw "$Stage failed ($LASTEXITCODE)" }
}
cmake -S . -B $Build -G "Visual Studio 17 2022" -A x64 -DCMAKE_CONFIGURATION_TYPES=Release
Assert-Exit "Configure"
cmake --build $Build --config Release --parallel 4
Assert-Exit "Compile"
ctest --test-dir $Build -C Release --output-on-failure --no-tests=error --output-log "$Build/tests.log" -V
Assert-Exit "CPU checks"
$bin = (Resolve-Path "$Build/bin/Release").Path
python final/tools/assets.py
Assert-Exit "Source assets"
python final/tools/check_pe.py $bin "$Build/imports.json"
Assert-Exit "PE and assets"
python final/tools/assets.py --negative "$bin/CGFinalProject.exe"
Assert-Exit "Missing and corrupted files"
$archive = Join-Path (Resolve-Path $Build).Path "Release_Windows_x64.zip"
Compress-Archive -Path "$bin/*" -DestinationPath $archive -CompressionLevel Optimal -Force
$folder = Join-Path $env:TEMP ("桃花源 运行检查 " + [guid]::NewGuid())
Expand-Archive -LiteralPath $archive -DestinationPath $folder
python final/tools/check_pe.py $folder
Assert-Exit "Extracted package"
$log=(Resolve-Path $Build).Path
$oldPath=$env:Path
try {
    $env:Path="$env:SystemRoot\System32;$env:SystemRoot"
    $p=Start-Process -FilePath "$folder/CGFinalProject.exe" -WorkingDirectory $log -ArgumentList '--verify-assets assets-ok.txt' -PassThru -Wait
    if ($p.ExitCode -ne 0) { throw "Unicode startup probe failed: $($p.ExitCode)" }
} finally {
    $env:Path=$oldPath
}
Get-Content "$Build/assets-ok.txt"
Write-Output "Standalone validation above does not create a graphics context."
