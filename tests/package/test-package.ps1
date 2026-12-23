# Tests a Windows package as a user gets it, on a computer without Qt or a
# Python of its own:
#   test-package.ps1 -Package TopMod-<version>-win64-setup.exe -PythonVersion 3.14.11
#     [-Associate] [-Folder <folder>] [-Older TopMod-<older>-win64-setup.exe [-TakenSince]]
#   test-package.ps1 -Package TopMod-<version>-win64.zip -Folder <where to unzip> -PythonVersion 3.14.11
#   test-package.ps1 -Package TopMod-<version>-x86_64.AppImage -Folder <where to unpack> -PythonVersion 3.14.11
# The installer is installed silently, the zip unpacked. The AppImage runs
# as it is, on Linux with PowerShell 7, and is unpacked only to see what it
# has; on a computer without a screen, run the test in xvfb-run. Then TopMod opens
# cube.obj and runs check.py, which imports dlfl, math, hashlib, random and
# checkhelper from its own folder, with PYTHONHOME and PYTHONPATH pointing
# elsewhere and a current folder that has a module of its own. Last, the
# installer's uninstaller must leave nothing in the program folder.
#
# While TopMod runs, the installer and the uninstaller must stop with exit
# code 3 and change nothing.
#
# -Associate: .obj files belong to another program first; the installer,
# with /ASSOCIATE, takes them, and the uninstaller gives them back.
# -Older: an older version is installed first, into -Folder, with a file
# that only it has. The package, installed without /D=, must go into the
# same folder, remove that file, and keep the choice of -Associate.
# -TakenSince, with -Older and -Associate: a third program takes .obj files
# after the older version was installed; the update must leave them to it.
#
# -SoftwareOpenGL: for a computer without a graphics card, such as GitHub's.
# TopMod calls opengl32.dll itself, so Qt's copy of Mesa is put in as
# opengl32.dll while TopMod runs, and taken out again.

param(
  [Parameter(Mandatory = $true)][string]$Package,
  [string]$Folder,
  [Parameter(Mandatory = $true)][string]$PythonVersion,
  [switch]$Associate,
  [string]$Older,
  [switch]$TakenSince,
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
$isAppImage = $Package.EndsWith('.AppImage')
$program = 'TopMod.exe'
if ($isAppImage) { $program = 'bin/TopMod' }
$uninstallKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod'
$settingsKey = 'HKLM:\Software\TopMod'
$shortcut = if ($env:ProgramData) { Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\TopMod.lnk' }
$objKey = 'HKLM:\Software\Classes\.obj'
$otherProgram = 'TopModTest.OtherProgram'
$otherKey = "HKLM:\Software\Classes\$otherProgram"
$laterProgram = 'TopModTest.LaterProgram'
$laterKey = "HKLM:\Software\Classes\$laterProgram"
# Files that only the older version has, one of them in a folder of its own
$olderFiles = @('scripts\only-in-older.py', 'retired\only-in-older.txt')
if (($Associate -or $Older) -and -not $isInstaller) { throw '-Associate and -Older are for the installer' }
if ($Older -and -not $Folder) { throw '-Older needs -Folder' }
if ($TakenSince -and -not ($Older -and $Associate)) { throw '-TakenSince needs -Older and -Associate' }
# Who has .obj files at the end
$objOwner = if ($TakenSince) { $laterProgram } else { $otherProgram }

function Get-Default([string]$key) {
  if (Test-Path $key) { return (Get-Item $key).GetValue('') }
  return $null
}
function Get-Setting([string]$name) {
  if (Test-Path $settingsKey) { return (Get-Item $settingsKey).GetValue($name) }
  return $null
}
function Install([string]$setup, [string[]]$options) {
  $arguments = @('/S') + $options
  # NSIS wants /D= last, without quotes
  if ($Folder -and -not $Older) { $arguments += "/D=$Folder" }
  Write-Host "Running $([IO.Path]::GetFileName($setup)) $($arguments -join ' ')"
  return (Start-Process -FilePath $setup -ArgumentList $arguments -Wait -PassThru).ExitCode
}

# What .obj had before the test, to put back at the end
$objExisted = Test-Path $objKey
$objBefore = Get-Default $objKey

try {
  if ($isInstaller) {
    $version = [regex]::Match([IO.Path]::GetFileName($Package), '^TopMod-(.+)-win64-setup\.exe$').Groups[1].Value
    $options = @()
    if ($Associate) {
      New-Item -Force "$otherKey\shell\open\command" | Out-Null
      Set-ItemProperty "$otherKey\shell\open\command" '(default)' 'notepad.exe "%1"'
      if (-not $objExisted) { New-Item $objKey | Out-Null }
      Set-ItemProperty $objKey '(default)' $otherProgram
      $options = @('/ASSOCIATE')
    }

    if ($Older) {
      $Older = (Resolve-Path $Older).Path
      $code = Start-Process -FilePath $Older -ArgumentList (@('/S') + $options + "/D=$Folder") -Wait -PassThru
      Check ($code.ExitCode -eq 0) "the older version installs into $Folder (exit code $($code.ExitCode))"
      $olderVersion = (Get-ItemProperty $uninstallKey).DisplayVersion
      Check ($olderVersion -ne $version) "the older version is listed as installed ($olderVersion)"
      foreach ($file in $olderFiles) { Check (Test-Path (Join-Path $Folder $file)) "the older version has $file" }
      if ($TakenSince) {
        Check ((Get-Default $objKey) -eq 'TopMod.obj') "the older version opens .obj files ($(Get-Default $objKey))"
        New-Item -Force "$laterKey\shell\open\command" | Out-Null
        Set-ItemProperty "$laterKey\shell\open\command" '(default)' 'notepad.exe "%1"'
        Set-ItemProperty $objKey '(default)' $laterProgram
        Write-Host "$laterProgram takes .obj files"
      }
      # Then the package, without /D= and without /ASSOCIATE: it must find
      # both in what the older version left in the registry
      $options = @()
    }

    $code = Install $Package $options
    Check ($code -eq 0) "the installer ends with 0 (it gave $code)"
    $installed = Get-ItemProperty $uninstallKey
    $where = $installed.InstallLocation
    if ($Folder) {
      Check ($where -eq $Folder) "it installs into $Folder ($where)"
    } else {
      Check ($where -eq (Join-Path $env:ProgramFiles 'TopMod')) "it installs into Program Files ($where)"
    }
    $Folder = $where
    Write-Host "Installed in $Folder"
    Check ($installed.DisplayVersion -eq $version) "Windows lists TopMod $version ($($installed.DisplayVersion))"
    Check (Test-Path (Join-Path $Folder 'Uninstall.exe')) 'there is an uninstaller'
    Check (Test-Path $shortcut) 'the Start menu has TopMod'
    if ($Older) {
      foreach ($file in $olderFiles) { Check (-not (Test-Path (Join-Path $Folder $file))) "$file, which only the older version had, is gone" }
      Check (-not (Test-Path (Join-Path $Folder 'retired'))) 'and so is its folder'
    }
    if ($TakenSince) {
      Check ((Get-Default $objKey) -eq $laterProgram) ".obj files still open with $laterProgram ($(Get-Default $objKey))"
      Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod.obj')) 'TopMod.obj is not there'
      Check ((Get-Setting 'AssociatedObj') -ne 1) "TopMod doesn't count .obj files as its own ($(Get-Setting 'AssociatedObj'))"
      $openWith = (Get-Item "$objKey\OpenWithProgids" -ErrorAction SilentlyContinue)
      Check (-not $openWith -or $openWith.GetValueNames() -notcontains 'TopMod.obj') '"Open with" does not offer TopMod'
    } elseif ($Associate) {
      Check ((Get-Default $objKey) -eq 'TopMod.obj') ".obj files open with TopMod ($(Get-Default $objKey))"
      $command = Get-Default 'HKLM:\Software\Classes\TopMod.obj\shell\open\command'
      Check ($command -eq "`"$Folder\TopMod.exe`" `"%1`"") "with the TopMod installed ($command)"
      Check ((Get-Setting 'PreviousObjHandler') -eq $otherProgram) "TopMod remembers that $otherProgram had them ($(Get-Setting 'PreviousObjHandler'))"
    } else {
      Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod.obj')) '.obj files are not associated by default'
    }
    $runtime = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64' -ErrorAction SilentlyContinue
    Check ($runtime -and $runtime.Installed -eq 1) "the Visual C++ runtime is installed ($($runtime.Version))"
  } elseif ($isAppImage) {
    $name = [IO.Path]::GetFileName($Package)
    Check ($name -match '^TopMod-.+-x86_64\.AppImage$') "the AppImage is called TopMod-<version>-x86_64.AppImage ($name)"
    $qt = @(& ldconfig -p | Select-String 'libQt6')
    Check ($qt.Count -eq 0) "this computer has no Qt ($($qt.Count) libraries)"
    New-Item -ItemType Directory -Force $Folder | Out-Null
    & chmod +x $Package
    Push-Location $Folder
    & $Package --appimage-extract | Out-Null
    Pop-Location
    $Folder = Join-Path $Folder 'squashfs-root/usr'
    Write-Host "Unpacked in $Folder"
    $python = 'python' + ($PythonVersion.Split('.')[0..1] -join '') + '.zip'
    foreach ($file in @('share/topmod/objs/cube.obj', 'share/topmod/scripts/extrude.py',
        'share/doc/TopMod/CommandReference.html', 'share/doc/TopMod/COPYING', 'share/doc/TopMod/licenses/Qt/README.txt',
        'share/doc/TopMod/licenses/Python/LICENSE.txt', "lib/$python", 'plugins/platforms/libqxcb.so')) {
      Check (Test-Path (Join-Path $Folder $file)) "the AppImage has $file"
    }
    $bundled = @(Get-ChildItem (Join-Path $Folder 'lib') -Filter '*.so*' | ForEach-Object { $_.Name })
    Write-Host "Libraries in the AppImage: $($bundled -join ' ')"
    # Every one from the system with the copyright file of its package, as
    # libxcb-cursor (Qt's and Python's are in share/doc/TopMod/licenses)
    $fromSystem = @($bundled | Where-Object { $_ -notmatch '^(libQt6|libicu|libpython)' })
    $copyrights = @(Get-ChildItem (Join-Path $Folder 'share/doc') -Recurse -Filter 'copyright')
    Check ($copyrights.Count -gt 0 -and (Test-Path (Join-Path $Folder 'share/doc/libxcb-cursor0/copyright'))) "the licences of the $($fromSystem.Count) libraries from the system ($($copyrights.Count) copyright files)"
    # What TopMod and Qt's plugin for X11 need: from the AppImage, or from
    # every Linux
    $env:LD_LIBRARY_PATH = Join-Path $Folder 'lib'
    $missing = @(& ldd (Join-Path $Folder 'bin/TopMod') (Join-Path $Folder 'plugins/platforms/libqxcb.so') | Select-String 'not found' | ForEach-Object { $_.Line.Trim() })
    Remove-Item Env:LD_LIBRARY_PATH
    Check ($missing.Count -eq 0) "this computer has the libraries that the AppImage leaves out ($($missing -join '; '))"
  } else {
    New-Item -ItemType Directory -Force $Folder | Out-Null
    Expand-Archive -Path $Package -DestinationPath $Folder
    $Folder = (Get-ChildItem $Folder -Directory | Select-Object -First 1).FullName
    Write-Host "Unpacked in $Folder"
    Check (Test-Path (Join-Path $Folder 'vcruntime140.dll')) 'the zip has the Visual C++ runtime'
  }
  Check (Test-Path (Join-Path $Folder $program)) "$program is there"
  # The copyright notices of the third-party code in the Qt libraries, as
  # PCRE2 in Qt Core
  $licences = if ($isAppImage) { Join-Path $Folder 'share/doc/TopMod/licenses' } else { Join-Path $Folder 'licenses' }
  $notices = Join-Path $licences 'Qt/third-party.txt'
  $core = if ($isAppImage) { 'lib/libQt6Core.so.6' } else { 'Qt6Core.dll' }
  $text = if (Test-Path $notices) { Get-Content -Raw -Encoding UTF8 $notices } else { '' }
  Check ($text -match '(?m)^PCRE2 ' -and $text -match "(?m)^In: .*$([regex]::Escape($core))") "the notices of the code of other projects in Qt are there, as PCRE2 in $core"
  if ($isAppImage) { Check (Test-Path (Join-Path $licences 'ICU/LICENSE')) "and ICU's licence" }
  $openssl = @(Get-ChildItem $Folder -Recurse -Include 'libcrypto*', 'libssl*', '_ssl.*', '_hashlib.*' | ForEach-Object { $_.Name })
  Check ($openssl.Count -eq 0) "OpenSSL is left out ($($openssl -join ', '))"

  # TopMod opens cube.obj and runs check.py, in a current folder with a
  # module that it must not find
  $result = Join-Path ([IO.Path]::GetTempPath()) "topmod-check-$PID.json"
  Remove-Item $result -ErrorAction SilentlyContinue
  $current = Join-Path ([IO.Path]::GetTempPath()) "topmod-current-$PID"
  New-Item -ItemType Directory -Force $current | Out-Null
  Set-Content (Join-Path $current 'cwdonly.py') 'FOUND = True'
  $env:TOPMOD_CHECK_RESULT = $result
  $nowhere = if ($isAppImage) { '/no-python-here' } else { 'C:\no-python-here' }
  $env:PYTHONHOME = $nowhere
  $env:PYTHONPATH = Join-Path $nowhere 'Lib'
  $mesa = Join-Path $Folder 'opengl32.dll'
  if ($SoftwareOpenGL) { Copy-Item (Join-Path $Folder 'opengl32sw.dll') $mesa }
  $model = Join-Path $Folder 'objs\cube.obj'
  $start = Join-Path $Folder $program
  if ($isAppImage) {
    $model = Join-Path $Folder 'share/topmod/objs/cube.obj'
    $start = $Package
  }
  $script = Join-Path $PSScriptRoot 'check.py'
  $topmod = Start-Process -FilePath $start -ArgumentList "--script `"$script`" `"$model`"" -WorkingDirectory $current -PassThru
  $waited = 0
  while (-not (Test-Path $result) -and -not $topmod.HasExited -and $waited -lt $Timeout) { Start-Sleep 1; $waited++ }
  $exited = $topmod.HasExited
  Check (-not $exited) 'TopMod is still running after the script'
  Check (Test-Path $result) "check.py wrote its result (after $waited s)"

  # Nothing changes while it runs
  if ($isInstaller -and -not $exited) {
    $code = Install $Package @()
    Check ($code -eq 3) "while TopMod runs, the installer stops with 3 (it gave $code)"
    $uninstaller = Join-Path $Folder 'Uninstall.exe'
    $code = (Start-Process -FilePath $uninstaller -ArgumentList '/S', "_?=$Folder" -Wait -PassThru).ExitCode
    Check ($code -eq 3) "and so does the uninstaller (it gave $code)"
    # Without _?= it runs a copy of itself, whose exit code is lost
    Start-Process -FilePath $uninstaller -ArgumentList '/S' -Wait | Out-Null
    Start-Sleep 5
    Check ((Test-Path $uninstaller) -and (Test-Path $model) -and (Test-Path $uninstallKey) -and (Test-Path $shortcut)) 'they changed nothing'
    Check ((Get-ItemProperty $uninstallKey).DisplayVersion -eq $version) 'TopMod is still listed as installed'
  }

  if (-not $topmod.HasExited) { Stop-Process -Id $topmod.Id -Force }
  $topmod.WaitForExit()
  if ($SoftwareOpenGL) { Remove-Item $mesa }
  Remove-Item -Recurse $current

  if (Test-Path $result) {
    $found = Get-Content $result -Raw | ConvertFrom-Json
    Remove-Item $result
    if ($isAppImage) {
      # Where the AppImage was while it ran
      Check ([bool]$found.appdir) "TopMod ran from the AppImage, in $($found.appdir)"
      $Folder = "$($found.appdir)/usr"
    }
    Write-Host "Python $($found.python), sys.prefix $($found.prefix)"
    Write-Host "sys.path: $($found.path -join '; ')"
    Check ($found.python -eq $PythonVersion) "Python is $PythonVersion"
    Check ($found.prefix -eq $Folder) 'Python is the one in the program folder'
    # And the folder of check.py, while it runs
    $outside = @($found.path | Where-Object { -not $_.StartsWith($Folder) })
    Check ($outside.Count -eq 1 -and $outside[0] -eq $PSScriptRoot) "sys.path is in the program folder, but for the script's own ($($outside -join '; '))"
    Check ($found.helper -eq 'tests/package') "check.py imports checkhelper from its own folder ($($found.helper))"
    Check (-not $found.cwdonly) "but nothing from the current folder ($($found.cwdonly))"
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
    Check (-not (Test-Path $settingsKey)) "TopMod's settings in the registry are gone"
    Check (-not (Test-Path $shortcut)) 'the Start menu entry is gone'
    Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod.obj')) 'TopMod.obj is gone'
    if ($Associate) {
      Check ((Get-Default $objKey) -eq $objOwner) ".obj files open with $objOwner ($(Get-Default $objKey))"
      $openWith = (Get-Item "$objKey\OpenWithProgids" -ErrorAction SilentlyContinue)
      Check (-not $openWith -or $openWith.GetValueNames() -notcontains 'TopMod.obj') '"Open with" no longer offers TopMod'
    }
  }
} finally {
  if ($Associate) {
    Remove-Item -Recurse -Force $otherKey, $laterKey -ErrorAction SilentlyContinue
    if (-not $objExisted) {
      Remove-Item -Recurse -Force $objKey -ErrorAction SilentlyContinue
    } elseif ($null -eq $objBefore) {
      Remove-ItemProperty $objKey '(default)' -ErrorAction SilentlyContinue
    } else {
      Set-ItemProperty $objKey '(default)' $objBefore
    }
  }
}

if ($failures -gt 0) { Write-Host "$failures checks failed"; exit 1 }
Write-Host 'All checks passed'
