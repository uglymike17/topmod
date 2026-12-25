# Makes the installer of an older TopMod27, for the package test's update:
#   make-older-installer.ps1 -Build build/msvc [-Makensis <makensis.exe>]
# (else the build's TOPMOD_MAKENSIS, or makensis on PATH or in NSIS's folder)
# after "cmake --build build/msvc --config Release --target packages". It
# takes the program that target installed in <build>/packages and its file
# lists, adds two files that only this version has, one of them in a folder
# of its own, and makes it with topmod.nsi as version 0.9.0-older:
# <build>/packages/older/TopMod27-0.9.0-older-win64-setup.exe

param(
  [Parameter(Mandatory = $true)][string]$Build,
  [string]$Makensis
)

$ErrorActionPreference = 'Stop'
$Build = (Resolve-Path $Build).Path
$packages = Join-Path $Build 'packages'
$source = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$version = '0.9.0-older'

$cache = Join-Path $Build 'CMakeCache.txt'
function Get-Cached([string]$name) {
  $line = Select-String -Path $cache -Pattern "^${name}:[A-Z]+=(.*)$"
  if ($line) { return $line.Matches[0].Groups[1].Value }
  return ''
}

# As package.cmake looks for it
if (-not $Makensis) { $Makensis = Get-Cached 'TOPMOD_MAKENSIS' }
if (-not $Makensis) {
  $found = Get-Command makensis -ErrorAction SilentlyContinue
  if ($found) { $Makensis = $found.Source }
  foreach ($folder in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
    if (-not $Makensis -and (Test-Path "$folder\NSIS\makensis.exe")) { $Makensis = "$folder\NSIS\makensis.exe" }
  }
  if (-not $Makensis) { throw 'makensis was not found: pass -Makensis' }
}
# The Visual C++ runtime that the build found
$redist = Get-Cached 'MSVC_REDIST_DIR'
$vcredist = Join-Path $redist 'vc_redist.x64.exe'
if (-not (Test-Path $vcredist)) { throw "vc_redist.x64.exe is not in $redist" }

$out = Join-Path $packages 'older'
if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force "$out\stage\scripts", "$out\stage\retired" | Out-Null
Set-Content "$out\stage\scripts\only-in-older.py" '# Only the older version has this file'
Set-Content "$out\stage\retired\only-in-older.txt" 'Only the older version has this file'

$files = @(Get-Content (Join-Path $packages 'files.nsh')) + @(
  'SetOutPath "$INSTDIR\scripts"'
  "File `"$out\stage\scripts\only-in-older.py`""
  'SetOutPath "$INSTDIR\retired"'
  "File `"$out\stage\retired\only-in-older.txt`"")
# Before the folders go
$unfiles = @(
  'Delete "$INSTDIR\scripts\only-in-older.py"'
  'Delete "$INSTDIR\retired\only-in-older.txt"'
  'RMDir "$INSTDIR\retired"') + @(Get-Content (Join-Path $packages 'unfiles.nsh'))
Set-Content -Encoding UTF8 "$out\files.nsh" $files
Set-Content -Encoding UTF8 "$out\unfiles.nsh" $unfiles

$installer = Join-Path $out "TopMod27-$version-win64-setup.exe"
& $Makensis -V2 -WX "-DVERSION=$version" "-DSOURCE_DIR=$source" "-DFILES=$out\files.nsh" "-DUNFILES=$out\unfiles.nsh" `
  "-DVCREDIST=$vcredist" "-DOUTFILE=$installer" (Join-Path $source 'packaging\windows\topmod.nsi')
if ($LASTEXITCODE -ne 0) { throw "makensis failed ($LASTEXITCODE)" }
Write-Host "$installer`: $((Get-Item $installer).Length) bytes"
