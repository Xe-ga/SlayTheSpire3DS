# Run in a fresh source checkout. All generated resources stay local.
[CmdletBinding()]
param(
    [string]$Game,
    [string]$Builder = (Join-Path $PSScriptRoot '..\StS3D-Builder-1.0.1.exe'),
    [switch]$HeadersOnly
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
function Assert-InputHash([string]$Path, [string]$Expected) {
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected) {
        throw "Unexpected version of $Path. See BUILDING.md."
    }
}
Assert-InputHash $Builder 'F958655EBB5841810E28130D0F1E241E185C99F949AB693566AC9C3A6486F0A0'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$assembly = [Reflection.Assembly]::LoadFrom((Resolve-Path -LiteralPath $Builder).Path)
if (-not $Game) {
    $find = $assembly.GetType('StS3D.Steam').GetMethod('Find',[Reflection.BindingFlags]'NonPublic, Static')
    $Game = $find.Invoke($null,@())
    if (-not $Game) { throw 'Specify the Steam game directory using -Game.' }
}
$Game = (Resolve-Path -LiteralPath $Game).Path
$jar = Join-Path $Game 'desktop-1.0.jar'
$java = Join-Path $Game 'jre\bin\java.exe'
Assert-InputHash $jar 'cfad868ac8d65a88e71a0bf096fb09f78811e553effe0787c5309a655e081673'
Assert-InputHash $java 'b4b477631cd2641763a29cfa7d051b7ea57820646c8587cb72b03552af4893e6'
$stage = Join-Path $root 'build\bootstrap'
if (Test-Path -LiteralPath $stage) { throw 'Use a clean checkout or move build\bootstrap aside first.' }
$null = New-Item -ItemType Directory -Path $stage -Force
$zip = [IO.Compression.ZipArchive]::new($assembly.GetManifestResourceStream('converter'))
try {
    [IO.Compression.ZipFileExtensions]::ExtractToDirectory($zip,$stage)
} finally { $zip.Dispose() }
Copy-Item -LiteralPath $jar -Destination $stage
$python = Join-Path $stage 'tools\runtime\python.exe'
$mode = if ($HeadersOnly) { 'headers' } else { 'full' }
& $python -I -X utf8 -B -u (Join-Path $PSScriptRoot 'bootstrap.py') $stage $java $mode
if ($LASTEXITCODE -ne 0) { throw 'Source preparation failed.' }
