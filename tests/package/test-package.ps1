# Tests a Windows package as a user gets it, on a computer without Qt or a
# Python of its own:
#   test-package.ps1 -Package TopMod-<version>-win64-setup.exe -PythonVersion 3.14.11
#   test-package.ps1 -Package TopMod-<version>-win64.zip -Folder <where to unzip> -PythonVersion 3.14.11
# The installer is installed silently, the zip unpacked. Then TopMod opens
# cube.obj and runs check.py, which imports dlfl and math, with PYTHONHOME
# and PYTHONPATH pointing elsewhere. Last, the installer's uninstaller must
# leave nothing in the program folder.
#
# -SoftwareOpenGL: for a computer without a graphics card, such as GitHub's.
# TopMod calls opengl32.dll itself, so Qt's copy of Mesa is put in as
# opengl32.dll while TopMod runs, and taken out again.

param(
  [Parameter(Mandatory = $true)][string]$Package,
  [string]$Folder,
  [Parameter(Mandatory = $true)][string]$PythonVersion,
  [switch]$SoftwareOpenGL,
  [int]$Timeout = 120
)

$ErrorActionPreference = 'Stop'
$failures = 0
function Check([bool]$ok, [string]$what) {
  if ($ok) { Write-Host "ok    $what" } else { Write-Host "FAIL  $what"; $script:failures++ }
}

$Package = (Resolve-Path $Package).Path
$isInstaller = $Package.EndsWith('.exe')
$uninstallKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod'
$shortcut = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\TopMod.lnk'

if ($isInstaller) {
  $arguments = @('/S')
  if ($Folder) { $arguments += "/D=$Folder" }  # NSIS wants it last, without quotes
  $setup = Start-Process -FilePath $Package -ArgumentList $arguments -Wait -PassThru
  Check ($setup.ExitCode -eq 0) "the installer ends with 0 (it gave $($setup.ExitCode))"
  $Folder = (Get-ItemProperty $uninstallKey).InstallLocation
  Write-Host "Installed in $Folder"
  Check (Test-Path (Join-Path $Folder 'Uninstall.exe')) 'there is an uninstaller'
  Check (Test-Path $shortcut) 'the Start menu has TopMod'
  Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod.obj')) '.obj files are not associated by default'
  $runtime = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64' -ErrorAction SilentlyContinue
  Check ($runtime -and $runtime.Installed -eq 1) "the Visual C++ runtime is installed ($($runtime.Version))"
} else {
  New-Item -ItemType Directory -Force $Folder | Out-Null
  Expand-Archive -Path $Package -DestinationPath $Folder
  $Folder = (Get-ChildItem $Folder -Directory | Select-Object -First 1).FullName
  Write-Host "Unpacked in $Folder"
  Check (Test-Path (Join-Path $Folder 'vcruntime140.dll')) 'the zip has the Visual C++ runtime'
}
Check (Test-Path (Join-Path $Folder 'TopMod.exe')) 'TopMod.exe is there'
$openssl = @(Get-ChildItem $Folder -Recurse -Include 'libcrypto*', 'libssl*', '_ssl.pyd', '_hashlib.pyd' | ForEach-Object { $_.Name })
Check ($openssl.Count -eq 0) "OpenSSL is left out ($($openssl -join ', '))"

# TopMod opens cube.obj and runs check.py
$result = Join-Path ([IO.Path]::GetTempPath()) "topmod-check-$PID.json"
Remove-Item $result -ErrorAction SilentlyContinue
$env:TOPMOD_CHECK_RESULT = $result
$env:PYTHONHOME = 'C:\no-python-here'
$env:PYTHONPATH = 'C:\no-python-here\Lib'
$mesa = Join-Path $Folder 'opengl32.dll'
if ($SoftwareOpenGL) { Copy-Item (Join-Path $Folder 'opengl32sw.dll') $mesa }
$model = Join-Path $Folder 'objs\cube.obj'
$script = Join-Path $PSScriptRoot 'check.py'
$topmod = Start-Process -FilePath (Join-Path $Folder 'TopMod.exe') -ArgumentList "--script `"$script`" `"$model`"" -PassThru
$waited = 0
while (-not (Test-Path $result) -and -not $topmod.HasExited -and $waited -lt $Timeout) { Start-Sleep 1; $waited++ }
$exited = $topmod.HasExited
if (-not $exited) { Stop-Process -Id $topmod.Id -Force }
$topmod.WaitForExit()
if ($SoftwareOpenGL) { Remove-Item $mesa }
Check (-not $exited) 'TopMod is still running after the script'
Check (Test-Path $result) "check.py wrote its result (after $waited s)"

if (Test-Path $result) {
  $found = Get-Content $result -Raw | ConvertFrom-Json
  Remove-Item $result
  Write-Host "Python $($found.python), sys.prefix $($found.prefix)"
  Write-Host "sys.path: $($found.path -join '; ')"
  Check ($found.python -eq $PythonVersion) "Python is $PythonVersion"
  Check ($found.prefix -eq $Folder) 'Python is the one in the program folder'
  $outside = @($found.path | Where-Object { -not $_.StartsWith($Folder) })
  Check ($outside.Count -eq 0) "sys.path is all in the program folder ($($outside -join '; '))"
  Check ($found.flags_isolated -eq 1) 'Python runs isolated'
  Check ($found.faces -eq 6 -and $found.edges -eq 12 -and $found.verts -eq 8) "cube.obj is open ($($found.faces) faces, $($found.edges) edges, $($found.verts) vertices)"
  Check (($found.subdivided -join ' ') -eq '24 48 26') "Catmull-Clark gives 24 faces, 48 edges, 26 vertices ($($found.subdivided -join ' '))"
  Check ([math]::Abs($found.farthest - [math]::Sqrt(9.0 / 8.0)) -lt 1e-9) "math works: the farthest vertex is at sqrt(9/8) ($($found.farthest))"
  Check ($found.sha256 -eq '1ca4cb3030e149372e1d470e68960b1d9c9013b9ab610d9db34e53167c154dbe') "hashlib.sha256 works ($($found.sha256))"
  Check ([math]::Abs([double]$found.random - 0.3014315110219562) -lt 1e-15) "random works: seeded with a text, it gives 0.3014315110219562 ($($found.random))"
  Check (-not $found.ssl) 'there is no ssl module'
}

if ($isInstaller) {
  # The uninstaller copies itself away and returns at once: wait for the folder to go
  $uninstall = Start-Process -FilePath (Join-Path $Folder 'Uninstall.exe') -ArgumentList '/S' -Wait -PassThru
  Check ($uninstall.ExitCode -eq 0) "the uninstaller ends with 0 (it gave $($uninstall.ExitCode))"
  $waited = 0
  while ((Test-Path $Folder) -and $waited -lt 60) { Start-Sleep 1; $waited++ }
  $left = @()
  if (Test-Path $Folder) { $left = @(Get-ChildItem $Folder -Recurse -Force | ForEach-Object { $_.FullName }) }
  Check (-not (Test-Path $Folder)) "the program folder is gone ($($left.Count) left: $($left -join '; '))"
  Check (-not (Test-Path $uninstallKey)) 'Windows no longer lists TopMod as installed'
  Check (-not (Test-Path $shortcut)) 'the Start menu entry is gone'
}

if ($failures -gt 0) { Write-Host "$failures checks failed"; exit 1 }
Write-Host 'All checks passed'
