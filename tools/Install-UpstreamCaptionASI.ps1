[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory = $true)]
    [ValidateNotNullOrEmpty()]
    [string]$SourceDll,

    [Parameter(Mandatory = $true)]
    [ValidateNotNullOrEmpty()]
    [string]$GameDirectory,

    [switch]$Force
)

$ErrorActionPreference = 'Stop'

$source = (Resolve-Path -LiteralPath $SourceDll).Path
$gameDir = (Resolve-Path -LiteralPath $GameDirectory).Path
$exe = Join-Path $gameDir 'AI6WIN.exe'
$destination = Join-Path $gameDir 'BinikuCaption.asi'

if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw "AI6WIN.exe was not found in GameDirectory: $gameDir"
}
if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw "Source DLL not found: $source"
}
if (([IO.Path]::GetFullPath($source)) -eq ([IO.Path]::GetFullPath($destination))) {
    throw 'SourceDll already points to the destination file.'
}
if ((Test-Path -LiteralPath $destination) -and -not $Force) {
    throw "Destination already exists: $destination. Back it up/remove it or rerun with -Force."
}

$sourceHash = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash
if ($PSCmdlet.ShouldProcess($destination, 'Copy upstream caption DLL as BinikuCaption.asi')) {
    Copy-Item -LiteralPath $source -Destination $destination -Force:$Force
    $destinationHash = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
    if ($sourceHash -ne $destinationHash) {
        Remove-Item -LiteralPath $destination -Force -ErrorAction SilentlyContinue
        throw 'SHA-256 mismatch after copying; destination was removed.'
    }
    Write-Host "Created: $destination"
    Write-Host "SHA-256: $destinationHash"
    Write-Host 'Only the destination filename/extension differs. The source file was left untouched.'
}
