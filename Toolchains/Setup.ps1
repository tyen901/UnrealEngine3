param([switch]$SkipZig)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Add-Type -AssemblyName System.IO.Compression.FileSystem

if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64' -and $env:PROCESSOR_ARCHITEW6432 -ne 'AMD64') {
    throw "The pinned Win32 toolchain requires an x86-64 Windows host."
}

$Root = Join-Path $PSScriptRoot '..\scratch\toolchain'
$Tools = @(
    @{
        Name = 'cmake'
        Url = 'https://github.com/Kitware/CMake/releases/download/v3.31.9/cmake-3.31.9-windows-x86_64.zip'
        Sha256 = 'dc16867d0c0ffb35026976aff119335d5b47def44e76ae82ffafdc1f98b3d59d'
    },
    @{
        Name = 'ninja'
        Url = 'https://github.com/ninja-build/ninja/releases/download/v1.13.1/ninja-win.zip'
        Sha256 = '26a40fa8595694dec2fad4911e62d29e10525d2133c9a4230b66397774ae25bf'
    },
    @{
        Name = 'zig'
        Url = 'https://ziglang.org/download/0.15.2/zig-x86_64-windows-0.15.2.zip'
        Sha256 = '3a0ed1e8799a2f8ce2a6e6290a9ff22e6906f8227865911fb7ddedc3cc14cb0c'
    }
)

New-Item -ItemType Directory -Force $Root | Out-Null
foreach ($Tool in $Tools) {
    if ($SkipZig -and $Tool.Name -eq 'zig') {
        continue
    }
    $Target = Join-Path $Root $Tool.Name
    $Stamp = Join-Path $Target '.sha256'
    if ((Test-Path $Stamp) -and ((Get-Content $Stamp -Raw).Trim() -eq $Tool.Sha256)) {
        continue
    }

    Write-Host "Installing $($Tool.Url)"
    $Archive = Join-Path $Root "$($Tool.Name).zip"
    Remove-Item -Recurse -Force $Target, $Archive -ErrorAction SilentlyContinue
    Invoke-WebRequest -UseBasicParsing -Uri $Tool.Url -OutFile $Archive
    $Stream = [IO.File]::OpenRead($Archive)
    try {
        $Hash = [Security.Cryptography.SHA256]::Create().ComputeHash($Stream)
    } finally {
        $Stream.Dispose()
    }
    $Actual = -join ($Hash | ForEach-Object { $_.ToString('x2') })
    if ($Actual -ne $Tool.Sha256) {
        Remove-Item -Force $Archive
        throw "SHA-256 mismatch for $($Tool.Url): expected $($Tool.Sha256), got $Actual"
    }
    # CMake and Zig archives wrap their contents in one versioned directory; extract
    # entries in place without it because renaming freshly extracted trees can be refused.
    $Zip = [IO.Compression.ZipFile]::OpenRead($Archive)
    try {
        $Prefix = ($Zip.Entries[0].FullName -split '/')[0] + '/'
        $Strip = @($Zip.Entries | Where-Object { -not $_.FullName.StartsWith($Prefix) }).Count -eq 0
        foreach ($Entry in $Zip.Entries) {
            $Relative = if ($Strip) { $Entry.FullName.Substring($Prefix.Length) } else { $Entry.FullName }
            if ($Relative -eq '') {
                continue
            }
            $Path = Join-Path $Target $Relative
            if ($Relative.EndsWith('/')) {
                New-Item -ItemType Directory -Force $Path | Out-Null
            } else {
                New-Item -ItemType Directory -Force (Split-Path $Path) | Out-Null
                [IO.Compression.ZipFileExtensions]::ExtractToFile($Entry, $Path)
            }
        }
    } finally {
        $Zip.Dispose()
    }
    Remove-Item -Force $Archive
    Set-Content -NoNewline -Path $Stamp -Value $Tool.Sha256
}
