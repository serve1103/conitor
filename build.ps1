param([string]$Compiler='clang++.exe')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path $env:TEMP ("ConitorBuild-"+[guid]::NewGuid())
$dst=Join-Path $root 'Conitor'
$runtime=Join-Path $dst 'Conitor.runtime'
New-Item -ItemType Directory $runtime | Out-Null
$source=Join-Path $root 'upstream.zip'
Invoke-WebRequest -UseBasicParsing 'https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/releases/download/v0.9.6/LibreHardwareMonitor.zip' -OutFile $source
if ((Get-FileHash $source).Hash -ne '086d9f1b5a99e643edc2cfaaac16051685b551e4c5ac0b32a57c58c0e529c001'){throw 'Unexpected archive hash'}
$archive=[IO.Compression.ZipFile]::OpenRead($source)
try {
    foreach($name in 'LibreHardwareMonitorLib','BlackSharp.Core','HidSharp','DiskInfoToolkit','RAMSPDToolkit-NDD','System.Memory','System.Buffers','System.Numerics.Vectors','System.Runtime.CompilerServices.Unsafe'){
        [IO.Compression.ZipFileExtensions]::ExtractToFile($archive.GetEntry("$name.dll"),"$runtime\$name.dll")
    }
} finally { $archive.Dispose() }
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize+ /target:winexe /platform:x64 "/out:$runtime\ConitorSensors.exe" "/reference:$runtime\LibreHardwareMonitorLib.dll" "$PSScriptRoot\ConitorSensors.cs"
if($LASTEXITCODE){throw 'Sensor build failed'}
$windres=Join-Path (Split-Path (Get-Command $Compiler).Source) 'windres.exe'
Push-Location $PSScriptRoot
try {
    & $windres -i Conitor.rc -O coff -o "$root\icon.o"
    if($LASTEXITCODE){throw 'Icon build failed'}
} finally { Pop-Location }
& $Compiler "$PSScriptRoot\Conitor.cpp" "$root\icon.o" -o "$dst\Conitor.exe" -std=c++17 -Wall -O2 -mwindows -municode -static -s -lgdiplus -lgdi32 -lole32 -loleaut32 -lwbemuuid -lshell32
if($LASTEXITCODE){throw 'Widget build failed'}
Copy-Item "$PSScriptRoot\README-ko.txt" $dst
if(Test-Path "$PSScriptRoot\LICENSE"){ Copy-Item "$PSScriptRoot\LICENSE" $dst }
Copy-Item "$PSScriptRoot\licenses" $dst -Recurse
$zip=Join-Path $root 'Conitor-Windows-x64.zip'
[IO.Compression.ZipFile]::CreateFromDirectory($dst,$zip,[IO.Compression.CompressionLevel]::Optimal,$true)
Get-FileHash $zip | Format-List Path,Hash
