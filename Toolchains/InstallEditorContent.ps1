$ErrorActionPreference = 'Stop'

Add-Type -AssemblyName System.Net.Http
$repo = Join-Path $PSScriptRoot '..'
$archive = 'https://archive.org/download/udkinstaller/UDKInstall-2013-02-BETA.exe'
$packages = @(
    @{
        Path = 'Engine/Content/Engine_MI_Shaders.upk'
        Start = 417207550L
        End = 432553270L
        Size = 29168441
        Sha256 = '4f030a5adc53be6a459673fd9a4ccd5ed9cb81677c2f8b54bab97d4a4f4d9408'
    },
    @{
        Path = 'UnrealEdGame/Content/SoundClassesAndModes.upk'
        Start = 1173986303L
        End = 1173988974L
        Size = 17985
        Sha256 = 'e7290884416666c969fd0b7fa395a2ef47a2c2516c63ed3cc34289f009252ed4'
    },
    @{
        Path = 'out/ExampleGame/Content/SoundClassesAndModes.upk'
        Start = 1173986303L
        End = 1173988974L
        Size = 17985
        Sha256 = 'e7290884416666c969fd0b7fa395a2ef47a2c2516c63ed3cc34289f009252ed4'
    }
)

function Get-ContentSha256([string]$path) {
    $stream = [System.IO.File]::OpenRead($path)
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '')
    } finally {
        $sha.Dispose()
        $stream.Dispose()
    }
}

$http = [System.Net.Http.HttpClient]::new()
try {
    foreach ($package in $packages) {
        $path = Join-Path $repo $package.Path
        if (Test-Path -LiteralPath $path) {
            if ((Get-ContentSha256 $path) -ne $package.Sha256) {
                throw "Existing $($package.Path) differs from the pinned package."
            }
            continue
        }

        Write-Host "Installing $($package.Path)"
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $path) | Out-Null
        $request = [System.Net.Http.HttpRequestMessage]::new([System.Net.Http.HttpMethod]::Get, "${archive}?entry=$($package.Start)")
        $request.Headers.Range = [System.Net.Http.Headers.RangeHeaderValue]::new($package.Start, $package.End)
        $pending = "$path.$PID.tmp"
        try {
            $response = $http.SendAsync($request, [System.Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
            try {
                $range = $response.Content.Headers.ContentRange
                if ([int]$response.StatusCode -ne 206 -or $null -eq $range -or
                    $range.From -ne $package.Start -or $range.To -ne $package.End -or
                    $range.Length -ne 1991343144L) {
                    throw "Archive did not return the requested range for $($package.Path)."
                }
                $stream = $response.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
                $deflate = [System.IO.Compression.DeflateStream]::new($stream, [System.IO.Compression.CompressionMode]::Decompress)
                $output = [System.IO.File]::Open($pending, [System.IO.FileMode]::CreateNew)
                try {
                    $buffer = [byte[]]::new(65536)
                    while (($read = $deflate.Read($buffer, 0, $buffer.Length)) -gt 0) {
                        if ($output.Length + $read -gt $package.Size) {
                            throw "Package exceeds the pinned size: $($package.Path)."
                        }
                        $output.Write($buffer, 0, $read)
                    }
                } finally {
                    $output.Dispose()
                    $deflate.Dispose()
                }
                if ((Get-Item -LiteralPath $pending).Length -ne $package.Size -or
                    (Get-ContentSha256 $pending) -ne $package.Sha256) {
                    throw "Package failed checksum verification: $($package.Path)."
                }
                [System.IO.File]::Move($pending, $path)
            } finally {
                $response.Dispose()
            }
        } finally {
            $request.Dispose()
            if (Test-Path -LiteralPath $pending) { Remove-Item -LiteralPath $pending }
        }
    }
} finally {
    $http.Dispose()
}
