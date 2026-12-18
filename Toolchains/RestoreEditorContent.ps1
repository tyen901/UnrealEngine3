param([string]$Source)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
# Only these four uncooked packages are absent from the upstream checkout.
$packages = @{
    'Engine/Content/Engine_MI_Shaders.upk' = 'bb25a9273e52fb2a6cc65bafacf529ca9993aef1e839260d3af9e8c67c89d5d9'
    'ExampleGame/Content/Maps/ExampleEntry.umap' = '933314d6af2b43f7a04efb6566939bfd8d3a26a2e4536beda24986b298cab0bb'
    'ExampleGame/Content/Maps/JoshContent.upk' = 'cae77dfa658862616ce3b32065848807d02fe3076748def08b4c8f1cffbd1738'
    'ExampleGame/Content/Sounds/SoundClassesAndModes.upk' = '8d7596b26e4f5d80c08e913e7ad14f527fa6821058d1aafd13532e80b16cd181'
}
$zip = $null
try {
    if ($Source -and (Test-Path -LiteralPath $Source -PathType Leaf)) {
        # The July 2013 collection has a .7z extension but uses the ZIP format.
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $zip = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Source).Path)
    }
    foreach ($name in $packages.Keys) {
        $dest = Join-Path $root $name
        if (Test-Path -LiteralPath $dest) { continue }
        if (!$Source) { throw "Missing $name. Run Setup.cmd with the path to the 2013 archive or its extracted root." }
        $null = [IO.Directory]::CreateDirectory((Split-Path $dest))
        $temp = $dest + '.' + [guid]::NewGuid()
        try {
            if ($zip) {
                $entry = $zip.GetEntry($name)
                if (!$entry -or $entry.Length -gt 110MB) { throw "Invalid or missing archive entry: $name" }
                [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $temp)
            } else {
                Copy-Item -LiteralPath (Join-Path $Source $name) -Destination $temp
            }
            $sha = [Security.Cryptography.SHA256]::Create()
            $stream = [IO.File]::OpenRead($temp)
            try {
                $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '')
            } finally {
                $stream.Dispose()
                $sha.Dispose()
            }
            if ($hash -ne $packages[$name]) {
                throw "Not the expected 10897 package: $name"
            }
            [IO.File]::Move($temp, $dest)
        } finally {
            if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp }
        }
    }
} finally {
    if ($zip) { $zip.Dispose() }
}
