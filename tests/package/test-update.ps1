# Tests an update as a user does it, on a Windows without TopMod27:
#   test-update.ps1 -Older TopMod27-<older>-win64-setup.exe -Package TopMod27-<version>-win64-setup.exe
#     [-SoftwareOpenGL] [-Pictures <folder>]
# The older version is one that was released, 1.2.0 or later. It is installed and
# started, so that it writes its own settings and keys. Then some of them get other
# values, as if the user had chosen them, and it starts once more, which writes them all
# again. After the update, the settings must be exactly the same, and the new version
# must show them: the background, the light, and the keys. Last, the uninstaller must
# leave nothing of both versions in the program folder. What becomes of the keys of 1.1, where some
# entries had other names, is in remeshing_tests.cc and language_tests.cc.
#
# It changes the settings of whoever runs it: it is for GitHub's machines only.

param(
  [Parameter(Mandatory = $true)][string]$Older,
  [Parameter(Mandatory = $true)][string]$Package,
  [switch]$SoftwareOpenGL,
  [string]$Pictures
)

$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'This test changes the settings of TopMod27 of the user: it runs on GitHub only' }
$failures = 0
function Check([bool]$ok, [string]$what) {
  if ($ok) { Write-Host "ok    $what" } else { Write-Host "FAIL  $what"; $script:failures++ }
}
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Win {
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out Rect rect);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr window);
}
'@

$Older = (Resolve-Path $Older).Path
$Package = (Resolve-Path $Package).Path
if (-not $Pictures) { $Pictures = [IO.Path]::GetTempPath() }
New-Item -ItemType Directory -Force $Pictures | Out-Null
$Pictures = (Resolve-Path $Pictures).Path
$uninstallKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod27'
$settingsKey = 'HKCU:\Software\TopMod27'
$folder = Join-Path $env:ProgramFiles 'TopMod27'
$program = Join-Path $folder 'topmod27.exe'
Check (-not (Test-Path $settingsKey) -and -not (Test-Path $folder)) 'TopMod27 was never here'

function Get-Version([string]$setup) { return [regex]::Match([IO.Path]::GetFileName($setup), '^TopMod27-(.+)-win64-setup\.exe$').Groups[1].Value }
function Install([string]$setup) {
  $code = (Start-Process -FilePath $setup -ArgumentList '/S' -Wait -PassThru).ExitCode
  $version = Get-Version $setup
  Check ($code -eq 0) "the installer of $version ends with 0 (it gave $code)"
  $installed = Get-ItemProperty $uninstallKey
  Check ($installed.DisplayVersion -eq $version) "Windows lists TopMod27 $version ($($installed.DisplayVersion))"
  Check ($installed.InstallLocation -eq $folder) "in $folder ($($installed.InstallLocation))"
}
# Opens a cube, takes a picture of the window, and closes it as the user does: then
# TopMod27 writes its settings
function Run([string]$name, [string[]]$press) {
  $mesa = Join-Path $folder 'opengl32.dll'
  if ($SoftwareOpenGL) { Copy-Item (Join-Path $folder 'opengl32sw.dll') $mesa }
  # This Mesa has the core profile that the drawing needs only when it is told so
  if ($SoftwareOpenGL) { $env:MESA_GL_VERSION_OVERRIDE = '3.3' }
  $topmod = Start-Process -FilePath $program -ArgumentList "`"$(Join-Path $folder 'objs\cube.obj')`"" -PassThru
  Remove-Item Env:MESA_GL_VERSION_OVERRIDE -ErrorAction SilentlyContinue
  # The splash screen goes after a second
  $waited = 0
  do { Start-Sleep 1; $waited++; $topmod.Refresh() } while (-not $topmod.HasExited -and $waited -lt 60 -and $topmod.MainWindowTitle -notlike '*cube*')
  Start-Sleep 4
  $topmod.Refresh()
  Check (-not $topmod.HasExited -and $topmod.MainWindowTitle -like '*cube*') "$name runs, with the cube ($($topmod.MainWindowTitle))"
  [Win]::SetForegroundWindow($topmod.MainWindowHandle) | Out-Null
  Start-Sleep 1
  foreach ($key in $press) { [Windows.Forms.SendKeys]::SendWait($key); Start-Sleep 1 }
  $r = New-Object Win+Rect
  [Win]::GetWindowRect($topmod.MainWindowHandle, [ref]$r) | Out-Null
  $picture = New-Object Drawing.Bitmap ($r.Right - $r.Left), ($r.Bottom - $r.Top)
  $graphics = [Drawing.Graphics]::FromImage($picture)
  $graphics.CopyFromScreen($r.Left, $r.Top, 0, 0, $picture.Size)
  $graphics.Dispose()
  $picture.Save((Join-Path $Pictures "$name.png"))
  $topmod.CloseMainWindow() | Out-Null
  $closed = $topmod.WaitForExit(30000)
  Check $closed "$name closes"
  if (-not $closed) { $topmod.Kill(); $topmod.WaitForExit() }
  if ($SoftwareOpenGL) { Remove-Item $mesa }
  # In the middle of the window: the background, and the cube, which is orange in the
  # usual light, and in the light chosen, which has no green, has more blue than green.
  # At the bottom: the background behind the numbers and modes, half as bright.
  $w = $picture.Width; $h = $picture.Height
  $seen = @{ background = 0; lit = 0; orange = 0; modes = 0 }
  for ($y = [int]($h*0.25); $y -lt $h*0.75; $y += 3) {
    for ($x = [int]($w*0.25); $x -lt $w*0.75; $x += 3) {
      $c = $picture.GetPixel($x, $y)
      if ($c.R -eq 127 -and $c.G -eq 127 -and $c.B -eq 0) { $seen.background++ }
      elseif ($c.R -gt 80 -and $c.B -gt $c.G) { $seen.lit++ }
      elseif ($c.R -gt 80 -and $c.G -gt $c.B + 15) { $seen.orange++ }
    }
  }
  for ($y = [int]($h*0.8); $y -lt $h; $y += 3) {
    for ($x = [int]($w*0.7); $x -lt $w*0.95; $x += 3) {
      $c = $picture.GetPixel($x, $y)
      if ([Math]::Abs($c.R - 64) -le 2 -and [Math]::Abs($c.G - 64) -le 2 -and $c.B -eq 0) { $seen.modes++ }
    }
  }
  $picture.Dispose()
  Write-Host "      in the picture of ${name}: $($seen.background) of the background chosen, $($seen.lit) in the light chosen, $($seen.orange) orange, $($seen.modes) behind the modes"
  return $seen
}
# Every setting, as text: <key>/<name> -> <type> <value>
function Get-Settings {
  $all = [ordered]@{}
  foreach ($key in @(Get-Item $settingsKey) + @(Get-ChildItem -Recurse $settingsKey)) {
    foreach ($name in $key.GetValueNames()) {
      $value = $key.GetValue($name)
      if ($value -is [byte[]]) { $value = [Convert]::ToBase64String($value) }
      $all["$($key.PSChildName)/$name"] = "$($key.GetValueKind($name)) $value"
    }
  }
  return $all
}
function Get-Different($before, $after, [string]$but = '^$') {
  return @($before.Keys | Where-Object { $_ -notmatch $but -and $before[$_] -ne $after[$_] } | ForEach-Object { "$_ was $($before[$_]), is $($after[$_])" })
}
function Find-Key([string]$name) { return @(Get-ChildItem -Recurse $settingsKey | Where-Object { $_.PSChildName -eq $name })[0].PSPath }
function Find-KeysFile { return @(Get-ChildItem -Recurse $env:LOCALAPPDATA, $env:APPDATA -Filter 'shortcuts_en_us.xml' -ErrorAction SilentlyContinue)[0].FullName }
function Get-UserKeys {
  $all = @{}
  foreach ($a in ([xml](Get-Content -Raw -Encoding UTF8 (Find-KeysFile))).DocumentElement.SelectNodes('action')) { $all["$($a.GetAttribute('context'))|$($a.GetAttribute('name'))"] = $a.GetAttribute('shortcut') }
  return $all
}

# The older version, and what its user chose
Install $Older
$olderProgram = (Get-FileHash $program).Hash
$olderName = Get-Version $Older
Run "$olderName-first" | Out-Null
$colors = Find-Key 'Colors'
$camera = Find-Key 'Camera'
Check ($colors -and $camera) 'it has written its settings'
# Colors as it wrote them itself: of other things, so that they are easy to tell
function Copy-Color([string]$from, [string]$to) {
  $key = Get-Item $colors
  Set-ItemProperty $colors $to $key.GetValue($from) -Type $key.GetValueKind($from)
}
Copy-Color 'NormalColor' 'ViewportColor'        # 127, 127, 0
Copy-Color 'FaceCentroidColor' 'WarmLightColor' # 127, 0, 127
Copy-Color 'FaceIDBgColor' 'CoolLightColor'     # 0, 0, 127
Set-ItemProperty $colors 'LightIntensity' '3.5'
Set-ItemProperty $camera 'Fov' '47'
Set-ItemProperty (Find-Key 'Save Options') 'AutoSaveDelay' 17
# TopMod27 fills its file of keys when the user opens the Preferences: this is such a
# file, as 1.2.0 and 1.3.0 write it, with the user's own keys for two entries
$keysFile = Find-KeysFile
Check ([bool]$keysFile) "and its file of keys ($keysFile)"
$own = @{ 'Catmull-Clark' = 'CTRL+ALT+SHIFT+K'; 'Show &Heads Up Display' = 'CTRL+ALT+SHIFT+J' }
$xml = New-Object Xml.XmlDocument
$xml.Load((Join-Path $PSScriptRoot '../data/shortcuts-1.2.xml'))
foreach ($name in $own.Keys) {
  $actions = @($xml.DocumentElement.SelectNodes('action') | Where-Object { $_.GetAttribute('name') -eq $name })
  Check ($actions.Count -eq 1) "it has the entry $name"
  foreach ($a in $actions) { $a.SetAttribute('shortcut', $own[$name]) }
}
$xml.Save($keysFile)
$pressHUD = '^%+j'; $pressCatmullClark = '^%+k'
$seen = Run "$olderName-chosen" $pressHUD, $pressCatmullClark
Check ($seen.background -gt 1000) "$olderName shows the background chosen"
Check ($seen.modes -gt 500) "and uses the user's key: it shows the modes"
$before = Get-Settings
$keysBefore = Get-UserKeys
Check ($before['Camera/Fov'] -match ' 47$') "$olderName keeps what the user chose ($($before['Camera/Fov']))"
Check ($before['Colors/WarmLightColor'] -eq $before['Colors/FaceCentroidColor']) 'and the light'
Check (@($keysBefore.Keys | Where-Object { $_ -like '*|Catmull-Clark' -and $keysBefore[$_] -eq $own['Catmull-Clark'] }).Count -ge 1) "and the keys ($($keysBefore.Count) entries)"
$keysHash = (Get-FileHash $keysFile).Hash

# The update
Install $Package
$name = Get-Version $Package
Check ((Get-FileHash $program).Hash -ne $olderProgram) 'topmod27.exe is another one'
$entries = @(Get-ChildItem 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall', 'HKLM:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall' | Where-Object { $_.GetValue('DisplayName') -like 'TopMod27*' })
Check ($entries.Count -eq 1) "Windows lists one TopMod27, not both ($($entries.Count))"
$different = Get-Different $before (Get-Settings)
Check ($different.Count -eq 0) "the installer leaves all $($before.Count) settings as they were ($($different -join '; '))"
Check ((Get-FileHash $keysFile).Hash -eq $keysHash) 'and the keys'

# The new version uses them, and writes back what it has
$seen = Run $name $pressHUD, $pressCatmullClark
Check ($seen.background -gt 1000) "$name shows the background that the user chose"
Check ($seen.lit -gt 500 -and $seen.lit -gt $seen.orange*20) 'and the cube in the light that the user chose'
Check ($seen.modes -gt 500) "and uses the user's key: it shows the modes"
# Where its windows are may change with their looks
$different = Get-Different $before (Get-Settings) '^MainWindow/(pos|size|.*Pos|.*Size)$'
Check ($different.Count -eq 0) "it keeps the settings ($($different -join '; '))"
$keys = Get-UserKeys
function Get-KeyOf([string]$entry) { return @($keys.Keys | Where-Object { $_ -like "*|$entry" } | ForEach-Object { $keys[$_] }) -join ' ' }
Check ((Get-KeyOf 'Catmull-Clark') -eq $own['Catmull-Clark']) "Catmull-Clark has its key ($(Get-KeyOf 'Catmull-Clark'))"
Check ((Get-KeyOf 'Show &Heads Up Display') -eq $own['Show &Heads Up Display']) "Show Heads Up Display has its key ($(Get-KeyOf 'Show &Heads Up Display'))"

# Nothing of both is left, but for the user's settings
Start-Process -FilePath (Join-Path $folder 'Uninstall.exe') -ArgumentList '/S' -Wait
$waited = 0
while ((Test-Path $folder) -and $waited -lt 60) { Start-Sleep 1; $waited++ }
$left = @()
if (Test-Path $folder) { $left = @(Get-ChildItem $folder -Recurse -Force | ForEach-Object { $_.FullName }) }
Check (-not (Test-Path $folder)) "the program folder is gone ($($left -join '; '))"
Check (Test-Path $settingsKey) 'the settings of the user stay'

if ($failures -gt 0) { Write-Host "$failures checks failed"; exit 1 }
Write-Host 'All checks passed'
