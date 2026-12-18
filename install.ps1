# Installs the `wren` command from Wren's releases on Windows:
#
#   irm https://wrenbrowser.com/runtime/cli/install.ps1 | iex
#
# That address redirects to this file in MultiboxLabs/wren-runtime.
#
# It installs the newest release's `wren`, which works with every release.
# $env:WREN_VERSION = "0.8.0" installs that release's instead; Windows has
# releases from 0.8.0. It goes in %LOCALAPPDATA%\Programs\Wren, or in
# $env:WREN_INSTALL_DIR when that is set. $env:WREN_RELEASES_URL fetches
# from a mirror of the releases page instead of GitHub.
#
# Everything is in Install-Wren, which runs on the last line, so a download
# cut off part way runs nothing.

function Install-Wren {
  $ErrorActionPreference = "Stop"
  $ProgressPreference = "SilentlyContinue"
  # Windows PowerShell 5.1 may offer only TLS 1.0, which GitHub refuses.
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

  $releases = if ($env:WREN_RELEASES_URL) { $env:WREN_RELEASES_URL } else { "https://github.com/MultiboxLabs/wren-runtime/releases" }
  $directory = if ($env:WREN_INSTALL_DIR) { $env:WREN_INSTALL_DIR } else { Join-Path $env:LOCALAPPDATA "Programs\Wren" }
  $from = if ($env:WREN_VERSION) { "$releases/download/v$($env:WREN_VERSION.TrimStart('v'))" } else { "$releases/latest/download" }
  $asset = "wren-windows-x64.exe"

  if ([Environment]::OSVersion.Platform -ne "Win32NT" -or -not [Environment]::Is64BitOperatingSystem) {
    throw "wren install: Wren's install.ps1 is for 64-bit Windows; on a Mac, run install.sh."
  }
  if ($env:PROCESSOR_ARCHITECTURE -eq "ARM64" -or $env:PROCESSOR_ARCHITEW6432 -eq "ARM64") {
    throw "wren install: Wren has no release for Windows on Arm."
  }

  $scratch = Join-Path ([IO.Path]::GetTempPath()) ("wren-install-" + [Guid]::NewGuid())
  New-Item -ItemType Directory -Path $scratch | Out-Null
  try {
    Write-Output "Downloading $asset from $from"
    $download = Join-Path $scratch "wren.exe"
    try {
      Invoke-WebRequest -UseBasicParsing -Uri "$from/$asset" -OutFile $download
    } catch {
      throw "wren install: Could not download $from/$asset (Windows has releases from 0.8.0)"
    }

    $sums = Join-Path $scratch "SHA256SUMS"
    Invoke-WebRequest -UseBasicParsing -Uri "$from/SHA256SUMS" -OutFile $sums
    $expected = Get-Content $sums |
      ForEach-Object { $parts = $_ -split "\s+", 2; if ($parts[1] -eq $asset -or $parts[1] -eq "*$asset") { $parts[0] } } |
      Select-Object -First 1
    if (-not $expected) {
      throw "wren install: SHA256SUMS does not list $asset. Nothing was installed."
    }
    $actual = (Get-FileHash -Algorithm SHA256 $download).Hash.ToLowerInvariant()
    if ($actual -ne $expected.ToLowerInvariant()) {
      throw "wren install: The download does not match SHA256SUMS (its SHA-256 is $actual). Nothing was installed."
    }

    New-Item -ItemType Directory -Force -Path $directory | Out-Null
    $wren = Join-Path $directory "wren.exe"
    Move-Item -Force $download $wren
    Write-Output "Installed $(& $wren --version) in $directory"

    $path = [Environment]::GetEnvironmentVariable("Path", "User")
    if (-not (($path -split ";") -contains $directory)) {
      Write-Output ""
      Write-Output "$directory is not on your PATH. Add it, then open a new terminal:"
      Write-Output ""
      Write-Output "  [Environment]::SetEnvironmentVariable('Path', `"$directory;`$([Environment]::GetEnvironmentVariable('Path', 'User'))`", 'User')"
    }
  } finally {
    Remove-Item -Recurse -Force $scratch -ErrorAction SilentlyContinue
  }
}

Install-Wren
