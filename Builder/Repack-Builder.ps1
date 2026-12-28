# For code updates with the same Steam inputs and RomFS layout as 1.0.1.
[CmdletBinding()]
param([string]$Builder = (Join-Path $PSScriptRoot '..\StS3D-Builder-1.0.1.exe'))
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if ((Get-FileHash -LiteralPath $Builder).Hash -ne 'F958655EBB5841810E28130D0F1E241E185C99F949AB693566AC9C3A6486F0A0') {
    throw 'Expected the original 1.0.1 builder.'
}
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$exe = (Resolve-Path -LiteralPath $Builder).Path
$assembly = [Reflection.Assembly]::LoadFrom($exe)
$stage = Join-Path $root 'build/forge'
$null = New-Item -ItemType Directory -Path $stage -Force
$elf = Join-Path $stage 'port.elf'
& arm-none-eabi-strip --strip-debug (Join-Path $root 'StS3D-Update.elf') -o $elf
if ($LASTEXITCODE -ne 0) { throw 'ARM strip failed.' }
$hbl = Join-Path $stage 'homebrew.elf'
& arm-none-eabi-strip --strip-debug (Join-Path $root 'StS3D-Homebrew.elf') -o $hbl
if ($LASTEXITCODE -ne 0) { throw 'Homebrew ELF strip failed.' }
$tool = (Get-Command 3dsxtool.exe -ErrorAction Stop).Source
$license = Join-Path (Split-Path $tool -Parent) '../../licenses/3dstools/COPYING'
$archive = Join-Path $stage 'converter.zip'
$source = $assembly.GetManifestResourceStream('converter')
$file = [IO.File]::Create($archive)
try { $source.CopyTo($file) } finally { $file.Dispose(); $source.Dispose() }
# Only replace the executable, package settings and recipe. Never zip a local
# build directory, which may contain a user's extracted Steam resources.
$zip = [IO.Compression.ZipFile]::Open($archive, [IO.Compression.ZipArchiveMode]::Update)
try {
    $changes = @{
        'app/port.elf' = $elf
        'app/homebrew.elf' = $hbl
        'tools/3dsxtool.exe' = $tool
        'tools/licenses/3dstools-COPYING.txt' = $license
        'app/pipeline.py' = Join-Path $PSScriptRoot 'pipeline.py'
        'app/StS3D.rsf' = Join-Path $root 'StS3D.rsf'
    }
    foreach ($item in $changes.GetEnumerator()) {
        $old = $zip.GetEntry($item.Key)
        if ($old) { $old.Delete() }
        $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$item.Value,$item.Key)
    }
} finally { $zip.Dispose() }
$icon = [Drawing.Icon]::ExtractAssociatedIcon($exe)
$file = [IO.File]::Create((Join-Path $stage 'App.ico'))
try { $icon.Save($file) } finally { $file.Dispose(); $icon.Dispose() }
& python.exe -B (Join-Path $PSScriptRoot 'release.py') --shell-only
if ($LASTEXITCODE -ne 0) { throw 'Builder compilation failed.' }
