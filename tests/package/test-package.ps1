# Tests a Windows package as a user gets it, on a computer without Qt or a
# Python of its own:
#   test-package.ps1 -Package TopMod27-<version>-win64-setup.exe -PythonVersion 3.14.11
#     [-Associate] [-Folder <folder>] [-Older TopMod27-<older>-win64-setup.exe [-TakenSince]]
#   test-package.ps1 -Package TopMod27-<version>-win64.zip -Folder <where to unzip> -PythonVersion 3.14.11
#   test-package.ps1 -Package TopMod27-<version>-x86_64.AppImage -Folder <where to unpack> -PythonVersion 3.14.11
#   test-package.ps1 -Package TopMod27-<version>-macos-arm64.dmg -Folder <where to copy the app> -PythonVersion 3.14.11
# The installer is installed silently, the zip unpacked. The AppImage runs
# as it is, on Linux with PowerShell 7, and is unpacked only to see what it
# has; on a computer without a screen, run the test in xvfb-run. The .dmg
# is mounted and TopMod27.app copied out of it, as into Applications. Then TopMod27 opens
# cube.obj and runs check.py, which imports dlfl, math, hashlib, random and
# checkhelper from its own folder and runs all generators of the
# package, with PYTHONHOME and PYTHONPATH pointing
# elsewhere and a current folder that has a module of its own. Last, the
# installer's uninstaller must leave nothing in the program folder.
#
# On macOS the app must be signed (ad hoc), for Apple Silicon only, and
# load no library from outside itself or the system. It is then started by
# opening a model, as from the Finder, and opens another one while it
# runs; "Open With" must offer it for .obj and .dlfl files, but it must
# not be the default for .obj files when another program can open them.
# Reading its window's title needs System Events and the accessibility
# permission, which GitHub's runners give.
#
# While TopMod27 runs, the installer and the uninstaller must stop with exit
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
# On macOS, TopMod27 must draw with Metal without being asked: it says which graphics
# API it uses, and that it has drawn a picture. Then it is started once more with
# --opengl. On Windows and Linux it is the other way round: OpenGL without being
# asked, and then once more with --qrhi, which is a trial there.
#
# -SoftwareOpenGL: for a computer without a graphics card, such as GitHub's.
# TopMod27 calls opengl32.dll itself, so Qt's copy of Mesa is put in as
# opengl32.dll while TopMod27 runs, and taken out again. TopMod27 must draw with
# the new code. -NoCoreProfile: this Mesa then has no core profile, and TopMod27
# must say that it draws with the old code.
#
# -OpenGLMayBeRefused: for GitHub's macOS 26, a virtual machine with software
# OpenGL only, where Qt refuses QOpenGLWidget. If Qt says so after a start with
# --opengl, in exactly these words, the drawing with OpenGL isn't tested, and the log
# says that. Any other message about OpenGL is a failure, there too, and so is any at
# all after a start without an option.

param(
  [Parameter(Mandatory = $true)][string]$Package,
  [string]$Folder,
  [Parameter(Mandatory = $true)][string]$PythonVersion,
  [switch]$Associate,
  [string]$Older,
  [switch]$TakenSince,
  [switch]$SoftwareOpenGL,
  [switch]$NoCoreProfile,
  [switch]$OpenGLMayBeRefused,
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
$isDmg = $Package.EndsWith('.dmg')
$program = 'topmod27.exe'
if ($isAppImage) { $program = 'bin/topmod27' }
if ($isDmg) { $program = 'MacOS/TopMod27' }
$uninstallKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod27'
$settingsKey = 'HKLM:\Software\TopMod27'
$shortcut = if ($env:ProgramData) { Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\TopMod27.lnk' }
$objKey = 'HKLM:\Software\Classes\.obj'
$otherProgram = 'TopModTest.OtherProgram'
$otherKey = "HKLM:\Software\Classes\$otherProgram"
$laterProgram = 'TopModTest.LaterProgram'
$laterKey = "HKLM:\Software\Classes\$laterProgram"
# Files that only the older version has, one of them in a folder of its own
$olderFiles = @('scripts\only-in-older.py', 'retired\only-in-older.txt')
if (($Associate -or $Older) -and -not $isInstaller) { throw '-Associate and -Older are for the installer' }
if ($NoCoreProfile -and -not $SoftwareOpenGL) { throw '-NoCoreProfile needs -SoftwareOpenGL' }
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

# As 1.2.0, 1.2.0-dev or 1.2.0-beta2, with no "-" left where nothing follows it
$file = [IO.Path]::GetFileName($Package)
Check ($file -cmatch '^TopMod27-\d+\.\d+\.\d+(-[a-z]+\d*)?-(win64(-setup)?\.(exe|zip)|x86_64\.AppImage|macos-arm64\.dmg)$') "the name has the version and the system ($file)"

# What .obj had before the test, to put back at the end
$objExisted = Test-Path $objKey
$objBefore = Get-Default $objKey

try {
  if ($isInstaller) {
    $version = [regex]::Match([IO.Path]::GetFileName($Package), '^TopMod27-(.+)-win64-setup\.exe$').Groups[1].Value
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
        Check ((Get-Default $objKey) -eq 'TopMod27.obj') "the older version opens .obj files ($(Get-Default $objKey))"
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
      Check ($where -eq (Join-Path $env:ProgramFiles 'TopMod27')) "it installs into Program Files ($where)"
    }
    $Folder = $where
    Write-Host "Installed in $Folder"
    Check ($installed.DisplayVersion -eq $version) "Windows lists TopMod27 $version ($($installed.DisplayVersion))"
    Check (Test-Path (Join-Path $Folder 'Uninstall.exe')) 'there is an uninstaller'
    Check (Test-Path $shortcut) 'the Start menu has TopMod27'
    if ($Older) {
      foreach ($file in $olderFiles) { Check (-not (Test-Path (Join-Path $Folder $file))) "$file, which only the older version had, is gone" }
      Check (-not (Test-Path (Join-Path $Folder 'retired'))) 'and so is its folder'
    }
    if ($TakenSince) {
      Check ((Get-Default $objKey) -eq $laterProgram) ".obj files still open with $laterProgram ($(Get-Default $objKey))"
      Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod27.obj')) 'TopMod27.obj is not there'
      Check ((Get-Setting 'AssociatedObj') -ne 1) "TopMod27 doesn't count .obj files as its own ($(Get-Setting 'AssociatedObj'))"
      $openWith = (Get-Item "$objKey\OpenWithProgids" -ErrorAction SilentlyContinue)
      Check (-not $openWith -or $openWith.GetValueNames() -notcontains 'TopMod27.obj') '"Open with" does not offer TopMod27'
    } elseif ($Associate) {
      Check ((Get-Default $objKey) -eq 'TopMod27.obj') ".obj files open with TopMod27 ($(Get-Default $objKey))"
      $command = Get-Default 'HKLM:\Software\Classes\TopMod27.obj\shell\open\command'
      Check ($command -eq "`"$Folder\topmod27.exe`" `"%1`"") "with the TopMod27 installed ($command)"
      Check ((Get-Setting 'PreviousObjHandler') -eq $otherProgram) "TopMod27 remembers that $otherProgram had them ($(Get-Setting 'PreviousObjHandler'))"
    } else {
      Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod27.obj')) '.obj files are not associated by default'
    }
    $runtime = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64' -ErrorAction SilentlyContinue
    Check ($runtime -and $runtime.Installed -eq 1) "the Visual C++ runtime is installed ($($runtime.Version))"
  } elseif ($isAppImage) {
    $name = [IO.Path]::GetFileName($Package)
    Check ($name -match '^TopMod27-.+-x86_64\.AppImage$') "the AppImage is called TopMod27-<version>-x86_64.AppImage ($name)"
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
    foreach ($file in @('share/topmod27/objs/cube.obj', 'share/topmod27/scripts/extrude.py',
        'share/doc/TopMod27/CommandReference.html', 'share/doc/TopMod27/COPYING', 'share/doc/TopMod27/licenses/Qt/README.txt',
        'share/doc/TopMod27/licenses/Python/LICENSE.txt', "lib/$python", 'plugins/platforms/libqxcb.so')) {
      Check (Test-Path (Join-Path $Folder $file)) "the AppImage has $file"
    }
    $bundled = @(Get-ChildItem (Join-Path $Folder 'lib') -Filter '*.so*' | ForEach-Object { $_.Name })
    Write-Host "Libraries in the AppImage: $($bundled -join ' ')"
    # Every one from the system with the copyright file of its package, as
    # libxcb-cursor (Qt's and Python's are in share/doc/TopMod27/licenses)
    $fromSystem = @($bundled | Where-Object { $_ -notmatch '^(libQt6|libicu|libpython)' })
    $copyrights = @(Get-ChildItem (Join-Path $Folder 'share/doc') -Recurse -Filter 'copyright')
    Check ($copyrights.Count -gt 0 -and (Test-Path (Join-Path $Folder 'share/doc/libxcb-cursor0/copyright'))) "the licences of the $($fromSystem.Count) libraries from the system ($($copyrights.Count) copyright files)"
    # What TopMod27 and Qt's plugin for X11 need: from the AppImage, or from
    # every Linux
    $env:LD_LIBRARY_PATH = Join-Path $Folder 'lib'
    $missing = @(& ldd (Join-Path $Folder 'bin/topmod27') (Join-Path $Folder 'plugins/platforms/libqxcb.so') | Select-String 'not found' | ForEach-Object { $_.Line.Trim() })
    Remove-Item Env:LD_LIBRARY_PATH
    Check ($missing.Count -eq 0) "this computer has the libraries that the AppImage leaves out ($($missing -join '; '))"
  } elseif ($isDmg) {
    $name = [IO.Path]::GetFileName($Package)
    Check ($name -match '^TopMod27-(.+)-macos-arm64\.dmg$') "the .dmg is called TopMod27-<version>-macos-arm64.dmg ($name)"
    $version = $Matches[1]
    $qt = @('/opt/homebrew/opt/qt', '/opt/homebrew/opt/qtbase', '/usr/local/opt/qt', (Join-Path $env:HOME 'Qt')) | Where-Object { Test-Path $_ }
    Check ($qt.Count -eq 0) "this computer has no Qt ($($qt -join ', '))"
    & codesign --verify --strict $Package 2>&1 | Out-Null
    Check ($LASTEXITCODE -eq 0) 'the .dmg is signed'
    # Mounted, and the app copied out of it, as a user drags it to Applications
    $mount = Join-Path ([IO.Path]::GetTempPath()) "topmod-dmg-$PID"
    New-Item -ItemType Directory -Force $mount | Out-Null
    & hdiutil attach -nobrowse -readonly -mountpoint $mount $Package | Out-Null
    Check ($LASTEXITCODE -eq 0) "the .dmg mounts ($mount)"
    $link = Get-Item (Join-Path $mount 'Applications') -ErrorAction SilentlyContinue
    Check ($link -and $link.LinkTarget -eq '/Applications') 'it has a link to Applications'
    New-Item -ItemType Directory -Force $Folder | Out-Null
    & ditto (Join-Path $mount 'TopMod27.app') (Join-Path $Folder 'TopMod27.app')
    & hdiutil detach $mount | Out-Null
    Remove-Item $mount -ErrorAction SilentlyContinue
    $app = Join-Path $Folder 'TopMod27.app'
    $Folder = Join-Path $app 'Contents'
    Write-Host "Copied to $app"
    $verify = & codesign --verify --deep --strict --verbose=2 $app 2>&1
    Check ($LASTEXITCODE -eq 0) "codesign --verify --deep --strict passes ($(($verify | Select-Object -Last 2) -join ' '))"
    $signature = (& codesign -dv $app 2>&1) -join ' '
    Check ($signature -match 'Signature=adhoc') 'it is signed ad hoc'
    $plist = Join-Path $Folder 'Info.plist'
    $short = & plutil -extract CFBundleShortVersionString raw $plist
    Check ($version.StartsWith($short)) "Info.plist has the version $short"
    $minimum = & plutil -extract LSMinimumSystemVersion raw $plist
    $system = & sw_vers -productVersion
    Check ($minimum -and [version]$minimum -le [version]$system) "it runs on macOS $minimum or newer (this one is $system)"
    $python = 'python' + ($PythonVersion.Split('.')[0..1] -join '') + '.zip'
    $dynload = 'Frameworks/python/lib-dynload'
    foreach ($file in @('Resources/topmod.icns', 'Resources/objs/cube.obj', 'Resources/scripts/extrude.py',
        'Resources/doc/CommandReference.html', 'Resources/COPYING', 'Resources/licenses/Qt/README.txt',
        'Resources/licenses/Python/LICENSE.txt', "Resources/$python", $dynload, 'PlugIns/platforms/libqcocoa.dylib',
        'Frameworks/QtCore.framework')) {
      Check (Test-Path (Join-Path $Folder $file)) "the app has $file"
    }
    # Every program and library in it is for Apple Silicon only
    $other = @(Get-ChildItem $Folder -Recurse -File | Where-Object { -not $_.LinkTarget } | ForEach-Object {
      $archs = & lipo -archs $_.FullName 2>$null
      if ($LASTEXITCODE -eq 0 -and $archs -ne 'arm64') { "$($_.Name) ($archs)" }
    })
    Check ($other.Count -eq 0) "all its code is for arm64 only ($($other -join ', '))"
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
  $licences = if ($isAppImage) { Join-Path $Folder 'share/doc/TopMod27/licenses' } elseif ($isDmg) { Join-Path $Folder 'Resources/licenses' } else { Join-Path $Folder 'licenses' }
  $notices = Join-Path $licences 'Qt/third-party.txt'
  $core = if ($isAppImage) { 'lib/libQt6Core.so.6' } elseif ($isDmg) { 'Frameworks/QtCore.framework/Versions/A/QtCore' } else { 'Qt6Core.dll' }
  $text = if (Test-Path $notices) { Get-Content -Raw -Encoding UTF8 $notices } else { '' }
  Check ($text -match '(?m)^PCRE2 ' -and $text -match "(?m)^In: .*$([regex]::Escape($core))") "the notices of the code of other projects in Qt are there, as PCRE2 in $core"
  if ($isAppImage) { Check (Test-Path (Join-Path $licences 'ICU/LICENSE')) "and ICU's licence" }
  $openssl = @(Get-ChildItem $Folder -Recurse -Include 'libcrypto*', 'libssl*', '_ssl.*', '_hashlib.*' | ForEach-Object { $_.Name })
  Check ($openssl.Count -eq 0) "OpenSSL is left out ($($openssl -join ', '))"

  # TopMod27 opens cube.obj and runs check.py, in a current folder with a
  # module that it must not find
  $result = Join-Path ([IO.Path]::GetTempPath()) "topmod-check-$PID.json"
  Remove-Item $result -ErrorAction SilentlyContinue
  $current = Join-Path ([IO.Path]::GetTempPath()) "topmod-current-$PID"
  New-Item -ItemType Directory -Force $current | Out-Null
  Set-Content (Join-Path $current 'cwdonly.py') 'FOUND = True'
  $env:TOPMOD_CHECK_RESULT = $result
  $nowhere = if ($isAppImage -or $isDmg) { '/no-python-here' } else { 'C:\no-python-here' }
  $env:PYTHONHOME = $nowhere
  $env:PYTHONPATH = Join-Path $nowhere 'Lib'
  $mesa = Join-Path $Folder 'opengl32.dll'
  if ($SoftwareOpenGL) { Copy-Item (Join-Path $Folder 'opengl32sw.dll') $mesa }
  $model = Join-Path $Folder 'objs\cube.obj'
  $start = Join-Path $Folder $program
  if ($isAppImage) {
    $model = Join-Path $Folder 'share/topmod27/objs/cube.obj'
    $start = $Package
  }
  # What TopMod27 says about its drawing. On macOS, dyld also names every library
  # it loads there.
  $loaded = Join-Path ([IO.Path]::GetTempPath()) "topmod-stderr-$PID.txt"
  $env:QT_FORCE_STDERR_LOGGING = '1'
  if ($SoftwareOpenGL -and -not $NoCoreProfile) { $env:MESA_GL_VERSION_OVERRIDE = '3.3' }
  if ($isDmg) {
    $model = Join-Path $Folder 'Resources/objs/cube.obj'
    $env:DYLD_PRINT_LIBRARIES = '1'
  }
  $script = Join-Path $PSScriptRoot 'check.py'
  $arguments = @{ FilePath = $start; ArgumentList = "--script `"$script`" `"$model`""; WorkingDirectory = $current; PassThru = $true; RedirectStandardError = $loaded }
  $topmod = Start-Process @arguments
  Remove-Item Env:QT_FORCE_STDERR_LOGGING, Env:MESA_GL_VERSION_OVERRIDE -ErrorAction SilentlyContinue
  if ($isDmg) { Remove-Item Env:DYLD_PRINT_LIBRARIES }
  $waited = 0
  while (-not (Test-Path $result) -and -not $topmod.HasExited -and $waited -lt $Timeout) { Start-Sleep 1; $waited++ }
  $exited = $topmod.HasExited
  Check (-not $exited) 'TopMod27 is still running after the script'
  Check (Test-Path $result) "check.py wrote its result (after $waited s)"
  # Metal draws the first picture once the script lets it
  $drawn = 'QRhi: the first picture is drawn'
  if ($isDmg) {
    $waited = 0
    while (-not $topmod.HasExited -and $waited -lt 60 -and -not (Select-String -Quiet -SimpleMatch $drawn $loaded -ErrorAction SilentlyContinue)) { Start-Sleep 1; $waited++ }
    Start-Sleep 2
    Check (-not $topmod.HasExited) 'and after it has drawn, too'
  }

  # Nothing changes while it runs
  if ($isInstaller -and -not $exited) {
    $code = Install $Package @()
    Check ($code -eq 3) "while TopMod27 runs, the installer stops with 3 (it gave $code)"
    $uninstaller = Join-Path $Folder 'Uninstall.exe'
    $code = (Start-Process -FilePath $uninstaller -ArgumentList '/S', "_?=$Folder" -Wait -PassThru).ExitCode
    Check ($code -eq 3) "and so does the uninstaller (it gave $code)"
    # Without _?= it runs a copy of itself, whose exit code is lost
    Start-Process -FilePath $uninstaller -ArgumentList '/S' -Wait | Out-Null
    Start-Sleep 5
    Check ((Test-Path $uninstaller) -and (Test-Path $model) -and (Test-Path $uninstallKey) -and (Test-Path $shortcut)) 'they changed nothing'
    Check ((Get-ItemProperty $uninstallKey).DisplayVersion -eq $version) 'TopMod27 is still listed as installed'
  }

  if (-not $topmod.HasExited) { Stop-Process -Id $topmod.Id -Force }
  $topmod.WaitForExit()
  if ($SoftwareOpenGL) { Remove-Item $mesa }
  $stderr = @(Get-Content $loaded)
  Remove-Item $loaded

  # Every message about OpenGL and QRhi, of TopMod27 and of Qt
  function Get-Said([string[]]$lines) { return @($lines | Where-Object { $_ -match 'qrhi|OpenGL' -and $_ -notmatch '^dyld' }) }
  # With QRhi it says two things, and nothing there may still need OpenGL's view
  function Check-Rhi([string[]]$said, [string]$api) {
    Check (@($said | Where-Object { $_ -match "^QRhi: $api on " }).Count -eq 1) "it uses $api ($($said -join '; '))"
    Check (@($said | Where-Object { $_ -match $drawn }).Count -eq 1) 'and has drawn a picture'
    Check ($said.Count -eq 2) 'without a complaint'
  }

  # The other drawing: OpenGL on macOS, and elsewhere QRhi, on Windows with Direct3D, so
  # without Mesa. With OpenGL it says nothing if all is well, so a script tells that
  # the window is there with the model.
  $option = if ($isDmg) { '--opengl' } else { '--qrhi' }
  $opened = Join-Path $current 'opened.txt'
  $opens = Join-Path $current 'opened.py'
  Set-Content $opens "import dlfl`nwith open(r'$opened', 'w') as f: f.write(str(len(dlfl.faces(False))))"
  $env:QT_FORCE_STDERR_LOGGING = '1'
  $other = Start-Process -FilePath $start -ArgumentList "$option --script `"$opens`" `"$model`"" -WorkingDirectory $current -PassThru -RedirectStandardError $loaded
  Remove-Item Env:QT_FORCE_STDERR_LOGGING
  $waited = 0
  while (-not $other.HasExited -and $waited -lt 60 -and -not ((Test-Path $opened) -and ($isDmg -or (Select-String -Quiet -SimpleMatch $drawn $loaded -ErrorAction SilentlyContinue)))) { Start-Sleep 1; $waited++ }
  Start-Sleep 2
  Check (-not $other.HasExited) "with $option, TopMod27 runs"
  Check ((Test-Path $opened) -and (Get-Content $opened) -eq '6') "and has opened the model (after $waited s)"
  if (-not $other.HasExited) { Stop-Process -Id $other.Id -Force }
  $other.WaitForExit()
  $saidOther = @(Get-Said (Get-Content $loaded))
  Remove-Item $loaded
  Remove-Item -Recurse $current

  $saidUsual = @(Get-Said $stderr)
  if ($isDmg) {
    Write-Host 'Started without an option:'
    Check-Rhi $saidUsual 'Metal'
    $said = $saidOther
  } else {
    Write-Host "Started with ${option}:"
    Check-Rhi $saidOther $(if ($isAppImage) { 'OpenGL' } else { 'Direct3D 11' })
    $said = $saidUsual
  }

  # The start with OpenGL
  $saysOld = @($said | Where-Object { $_ -match 'the model is drawn with the old code' }).Count -gt 0
  # Qt's two messages, on one line or on two, and nothing else on it
  $broken = 'Detected software OpenGL backend, which is known to be broken on macOS Tahoe( \([0-9.]+\))?'
  $refused = 'QOpenGLWidget is not supported on this platform'
  $isRefused = $OpenGLMayBeRefused -and @($said -match $broken).Count -gt 0 -and @($said -match $refused).Count -gt 0
  if ($isRefused) { $said = @($said | Where-Object { $_ -cnotmatch "^($broken[;.]?|$refused\.?|$broken; $refused\.?)\s*$" }) }
  if ($isRefused -and $said.Count -eq 0) {
    Write-Host '**********************************************************************'
    Write-Host 'NOT TESTED: the drawing with --opengl. Qt refuses QOpenGLWidget on this'
    Write-Host 'computer, which has only software OpenGL. Metal, the usual one, is tested.'
    Write-Host '**********************************************************************'
    if ($env:GITHUB_ACTIONS) { Write-Host '::warning::The drawing of the packaged app with --opengl was NOT tested here: Qt refuses QOpenGLWidget on this computer' }
  }
  elseif ($NoCoreProfile) { Check $saysOld "without a core profile, TopMod27 draws with the old code ($($said -join '; '))" }
  else { Check ($said.Count -eq 0) "with OpenGL, TopMod27 draws with the new code ($($said -join '; '))" }

  if ($isDmg) {
    # Libraries from the app or from the system: /usr/lib and /System,
    # which the dyld cache has. dyld 4 puts the library's UUID before
    # its path: dyld[1234]: <UUID> /usr/lib/libSystem.B.dylib
    $libraries = @($stderr | ForEach-Object { if ($_ -match '^dyld\[[0-9]+\]: (?:<[^>]*> )?(/.*)$') { $Matches[1] } })
    $appPath = $app -replace '^/private', ''
    $outsideLibraries = @($libraries | ForEach-Object { $_ -replace '^/private', '' } | Where-Object {
      -not $_.StartsWith("$appPath/") -and -not $_.StartsWith('/usr/lib/') -and -not $_.StartsWith('/System/') })
    $fromApp = @($libraries | Where-Object { ($_ -replace '^/private', '').StartsWith("$appPath/") })
    Write-Host "dyld loaded $($libraries.Count) libraries, $($fromApp.Count) of them from the app"
    if ($libraries.Count -eq 0 -or $fromApp.Count -eq 0) {
      Write-Host "TopMod27's stderr, $($stderr.Count) lines, the first 20:"
      $stderr | Select-Object -First 20 | ForEach-Object { Write-Host "  $_" }
    }
    Check ($libraries.Count -gt 0 -and $fromApp.Count -gt 0) 'dyld named the libraries it loaded'
    Check ($outsideLibraries.Count -eq 0) "none from outside the app or the system ($($outsideLibraries -join '; '))"
    $pythonModules = @($fromApp | Where-Object { $_ -match '/lib-dynload/' })
    Check ($pythonModules.Count -gt 0) "Python's extension modules came from the app ($($pythonModules.Count))"

    # As from the Finder: TopMod27 starts by opening a model, then opens
    # another one while it runs, in the same window
    $lsregister = '/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister'
    $jxa = Join-Path ([IO.Path]::GetTempPath()) "topmod-handlers-$PID.js"
    Set-Content $jxa @'
ObjC.import('AppKit');
function run(argv) {
  var ws = $.NSWorkspace.sharedWorkspace;
  var url = $.NSURL.fileURLWithPath(argv[0]);
  var apps = ws.URLsForApplicationsToOpenURL(url);
  var names = [];
  for (var i = 0; i < apps.count; i++) names.push(apps.objectAtIndex(i).path.js);
  var standard = ws.URLForApplicationToOpenURL(url);
  return JSON.stringify({ apps: names, standard: standard.isNil() ? null : standard.path.js });
}
'@
    # Which program macOS chooses for .obj files, to see what makes it TopMod27. Asked
    # for a model in the app and for a copy elsewhere, which may not be the same.
    $elsewhere = Join-Path ([IO.Path]::GetTempPath()) "topmod-$PID.obj"
    Copy-Item (Join-Path $Folder 'Resources/objs/cube.obj') $elsewhere
    function Show-ObjDefault([string]$when) {
      foreach ($file in @((Join-Path $Folder 'Resources/objs/cube.obj'), $elsewhere)) {
        $handlers = & osascript -l JavaScript $jxa $file | ConvertFrom-Json
        $topmods = @($handlers.apps | Where-Object { $_ -match '/TopMod27\.app$' })
        $where = if ($file -eq $elsewhere) { 'elsewhere' } else { 'in the app' }
        Write-Host "DEFAULT ${when}, .obj ${where}: $($handlers.standard); of $(@($handlers.apps).Count) programs, first $(@($handlers.apps)[0]); TopMod27: $(if ($topmods) { $topmods -join ', ' } else { 'none' })"
      }
    }
    Show-ObjDefault 'before the app is registered'
    & $lsregister -f $app
    Start-Sleep 2
    Show-ObjDefault 'after it is registered'
    function Get-Title([int]$id) {
      $title = & osascript -e "tell application `"System Events`" to get name of windows of (first process whose unix id is $id)" 2>&1
      return ($title -join ' ')
    }
    function Wait-Title([int]$id, [string]$file) {
      $waited = 0
      while ($waited -lt $Timeout) {
        $title = Get-Title $id
        if ($title -match [regex]::Escape($file)) { return $title }
        Start-Sleep 1; $waited++
      }
      return $title
    }
    # The processes of this TopMod27.app
    function Get-TopMods { return @(& pgrep -f "$appPath/Contents/MacOS/TopMod27" | ForEach-Object { [int]$_ }) }
    $first = Join-Path $Folder 'Resources/objs/cube.obj'
    $second = Join-Path $Folder 'Resources/objs/dodecahedron.obj'
    Start-Sleep 2
    & open -a $app $first
    $waited = 0
    while ((Get-TopMods).Count -eq 0 -and $waited -lt $Timeout) { Start-Sleep 1; $waited++ }
    $running = Get-TopMods
    Check ($running.Count -eq 1) "open -a starts TopMod27 ($($running.Count) running)"
    if ($running.Count -ge 1) {
      $id = $running[0]
      $title = Wait-Title $id 'cube.obj'
      Check ($title -match 'cube\.obj') "with the model it was asked to open (its window: $title)"
      Show-ObjDefault 'after it opened a model'
      & open -a $app $second
      $title = Wait-Title $id 'dodecahedron.obj'
      Check ($title -match 'dodecahedron\.obj') "while it runs, it opens another one (its window: $title)"
      $running = Get-TopMods
      Check ($running.Count -eq 1 -and $running[0] -eq $id) "in the TopMod27 that runs ($($running.Count) running)"
      Get-TopMods | ForEach-Object { Stop-Process -Id $_ -Force }
    }

    # "Open With" offers TopMod27, which is not the default for .obj files
    # when another program can open them
    $dlfl = Join-Path ([IO.Path]::GetTempPath()) "topmod-$PID.dlfl"
    Set-Content $dlfl '# a DLFL file'
    foreach ($file in @($first, $dlfl)) {
      $handlers = & osascript -l JavaScript $jxa $file | ConvertFrom-Json
      $ours = @($handlers.apps | Where-Object { ($_ -replace '^/private', '') -eq $appPath })
      $extension = [IO.Path]::GetExtension($file)
      Write-Host "$extension files: $($handlers.apps -join ', '); by default $($handlers.standard)"
      Check ($ours.Count -eq 1) "Open With offers TopMod27 for $extension files"
      if ($extension -eq '.obj') {
        $others = @($handlers.apps | Where-Object { ($_ -replace '^/private', '') -ne $appPath })
        $isDefault = ($handlers.standard -replace '^/private', '') -eq $appPath
        # What each of them asks for, to see why macOS chooses that one: Owner,
        # Default or Alternate for this type, or only for any file
        $ourRanks = @()
        if ($isDefault) {
          foreach ($other in $handlers.apps) {
            $types = & plutil -extract CFBundleDocumentTypes json -o - (Join-Path $other 'Contents/Info.plist') 2>$null | ConvertFrom-Json
            $claims = @($types | Where-Object { $_.LSItemContentTypes -contains 'public.geometry-definition-format' -or $_.CFBundleTypeExtensions -contains 'obj' } |
              ForEach-Object { "$($_.CFBundleTypeRole), rank $(if ($_.LSHandlerRank) { $_.LSHandlerRank } else { 'Default, as none is given' })" })
            if ($ours -contains $other) { $ourRanks = @($claims) }
            Write-Host "  $other asks for .obj: $(if ($claims) { $claims -join '; ' } else { 'not by name' })"
          }
        }
        # On GitHub's macOS 15, TopMod27 is the default once the tests have started it from
        # the folder it was built in, although it asks for rank Alternate, the lowest one,
        # and the nine Xcodes there ask for Default. TopMod27 never asks to be the default,
        # and we found nothing in it that causes this, so there it is only a warning, as
        # long as TopMod27 asks for Alternate and nothing more. Elsewhere it is a failure.
        $onlyAlternate = $ourRanks.Count -gt 0 -and @($ourRanks | Where-Object { $_ -notmatch 'rank Alternate$' }).Count -eq 0
        if ($others.Count -gt 0 -and $isDefault -and $system -match '^15(\.|$)' -and $onlyAlternate) {
          $text = "macOS $system opens .obj files with TopMod27 by default, although TopMod27 asks for rank Alternate and $($others.Count) others can open them."
          if ($env:GITHUB_ACTIONS) { Write-Host "::warning::$text" } else { Write-Warning $text }
        } else {
          Check ($others.Count -eq 0 -or -not $isDefault) "TopMod27 is not their default when another program opens them ($($others.Count) others)"
        }
      }
    }
    Remove-Item $dlfl, $jxa, $elsewhere
  }

  if (Test-Path $result) {
    $found = Get-Content $result -Raw | ConvertFrom-Json
    Remove-Item $result
    if ($isAppImage) {
      # Where the AppImage was while it ran
      Check ([bool]$found.appdir) "TopMod27 ran from the AppImage, in $($found.appdir)"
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
    Check (($found.generators -join ' ') -eq 'branching.py fractals.py lattice.py tpms.py voronoi.py') "the package has the generators ($($found.generators -join ' '))"
    foreach ($name in $found.generators) {
      $made = $found.made.$name
      Check ($made -and -not $made.error -and $made.faces -gt 50 -and $made.faces -eq $made.made -and $made.open_edges -eq 0) "$name makes a closed model ($($made.faces) faces, $($made.open_edges) open edges, $($made.seconds) s) $($made.error)"
    }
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
    Check (-not (Test-Path $uninstallKey)) 'Windows no longer lists TopMod27 as installed'
    Check (-not (Test-Path $settingsKey)) "TopMod27's settings in the registry are gone"
    Check (-not (Test-Path $shortcut)) 'the Start menu entry is gone'
    Check (-not (Test-Path 'HKLM:\Software\Classes\TopMod27.obj')) 'TopMod27.obj is gone'
    if ($Associate) {
      Check ((Get-Default $objKey) -eq $objOwner) ".obj files open with $objOwner ($(Get-Default $objKey))"
      $openWith = (Get-Item "$objKey\OpenWithProgids" -ErrorAction SilentlyContinue)
      Check (-not $openWith -or $openWith.GetValueNames() -notcontains 'TopMod27.obj') '"Open with" no longer offers TopMod27'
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
