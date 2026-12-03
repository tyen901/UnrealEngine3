$ErrorActionPreference = 'Stop'
$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $VsWhere -PathType Leaf)) { exit 1 }

$Json = & $VsWhere -version '[17.0,18.0)' -products '*' -requires `
    'Microsoft.VisualStudio.Component.VC.CLI.Support' `
    'Microsoft.VisualStudio.Component.VC.14.44.17.14.CLI.Support' `
    -requiresAny -format json
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$Installs = ($Json -join [Environment]::NewLine) | ConvertFrom-Json | Sort-Object { [version]$_.installationVersion } -Descending
foreach ($Install in $Installs) {
    $Tools = Join-Path $Install.installationPath 'VC\Tools\MSVC'
    if (-not (Test-Path -LiteralPath $Tools -PathType Container)) { continue }
    foreach ($Version in (Get-ChildItem -LiteralPath $Tools -Filter '14.44.*' -Directory)) {
        if (Test-Path -LiteralPath (Join-Path $Version.FullName 'bin\Hostx64\x86\cl.exe') -PathType Leaf) {
            Write-Output $Install.installationPath
            exit 0
        }
    }
}
exit 1
