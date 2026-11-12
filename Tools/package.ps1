<#
.SYNOPSIS
  Build, cook, stage, pak, archive, and zip a Win64 Shipping package for LiveAtNine.

.DESCRIPTION
  Thin wrapper around UE 5.8 RunUAT.bat BuildCookRun.
  Requires an explicit -TeamName (never guessed). Never deletes existing output.
  After a real package, verifies D9 loose CSV staging before success.
  Use -DryRun to print the exact command and paths without building.

.PARAMETER TeamName
  Submission team name. Zip is named <TeamName>_LiveAtNine.zip.

.PARAMETER EngineDir
  Path to the Unreal Engine root (contains Engine\Build\BatchFiles\RunUAT.bat).
  If omitted, uses $env:UE_ENGINE_DIR when set.

.PARAMETER OutputDirectory
  Directory that receives the UAT archive and the final zip.
  Defaults to <project>\Saved\Packages.

.PARAMETER DryRun
  Print planned paths and the exact RunUAT command; do not build or zip.

.PARAMETER Help
  Show this help and exit.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $false)]
    [string]$TeamName,

    [Parameter(Mandatory = $false)]
    [string]$EngineDir,

    [Parameter(Mandatory = $false)]
    [string]$OutputDirectory,

    [switch]$DryRun,

    [Alias('h')]
    [switch]$Help
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$GameName = 'LiveAtNine'
$MaxZipBytes = 1GB
$RequiredLooseCsv = @(
    '_Game/Data/Events.csv',
    '_Game/Data/Days.csv',
    '_Game/Data/Text/Ui.csv'
)

function Write-Step {
    param([string]$Message)
    Write-Host "[package] $Message"
}

function Show-Usage {
    @"
Tools/package.ps1 - Win64 Shipping BuildCookRun wrapper for LiveAtNine

USAGE
  powershell -File Tools\package.ps1 -TeamName <Name> [-EngineDir <path>] [-OutputDirectory <path>] [-DryRun]
  powershell -File Tools\package.ps1 -Help

REQUIRED
  -TeamName          Submission team name (never guessed). Zip: <TeamName>_LiveAtNine.zip

OPTIONAL
  -EngineDir         UE root containing Engine\Build\BatchFiles\RunUAT.bat
                     Falls back to env UE_ENGINE_DIR. No silent default install path.
  -OutputDirectory   Archive + zip destination (default: <project>\Saved\Packages)
  -DryRun            Print exact RunUAT command and paths; do not build
  -Help              Show this help

BEHAVIOUR
  - Platform Win64, clientconfig Shipping, cook + build + stage + pak + archive
  - Refuses to overwrite an existing zip
  - Rejects zips larger than 1 GB
  - After a real package, verifies D9 loose CSVs inside the archive:
      Events.csv, Days.csv, Text/Ui.csv under Content/_Game/Data
"@
}

function Resolve-ProjectRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
}

function Resolve-EngineRoot {
    param([string]$Explicit)

    if (-not [string]::IsNullOrWhiteSpace($Explicit)) {
        return (Resolve-Path $Explicit).Path
    }
    if (-not [string]::IsNullOrWhiteSpace($env:UE_ENGINE_DIR)) {
        Write-Step "Using EngineDir from UE_ENGINE_DIR=$env:UE_ENGINE_DIR"
        return (Resolve-Path $env:UE_ENGINE_DIR).Path
    }
    return $null
}

function Test-RunUat {
    param([string]$Root)
    return (Test-Path -LiteralPath (Join-Path $Root 'Engine\Build\BatchFiles\RunUAT.bat'))
}

function Get-ArchiveZipEntries {
    param([string]$ZipPath)

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead($ZipPath)
    try {
        return @($zip.Entries | ForEach-Object { $_.FullName.Replace('\', '/') })
    }
    finally {
        $zip.Dispose()
    }
}

function Test-D9LooseCsvInZip {
    param(
        [string]$ZipPath,
        [string[]]$RequiredRelative
    )

    Write-Step "Verifying D9 loose CSV staging inside $ZipPath"
    $entries = Get-ArchiveZipEntries -ZipPath $ZipPath
    $missing = @()

    foreach ($rel in $RequiredRelative) {
        $needle = "Content/$rel"
        $hit = $entries | Where-Object {
            $_ -eq $needle -or $_.EndsWith("/$needle") -or $_.EndsWith($needle)
        } | Select-Object -First 1

        if ($hit) {
            Write-Step "  OK  $needle  (matched: $hit)"
        }
        else {
            Write-Step "  MISSING  $needle"
            $missing += $needle
        }
    }

    if ($missing.Count -gt 0) {
        throw ("D9 verification failed. Missing loose CSV(s): {0}" -f ($missing -join ', '))
    }
    Write-Step 'D9 verification passed.'
}

if ($Help) {
    Show-Usage
    exit 0
}

if ([string]::IsNullOrWhiteSpace($TeamName)) {
    Write-Error "TeamName is required (never guessed). Example: -TeamName MyTeam  or  -Help"
    exit 1
}

# Sanitize for a Windows file name; keep the caller-facing name otherwise intact.
$SafeTeam = ($TeamName -replace '[<>:"/\\|?*]', '_').Trim()
if ([string]::IsNullOrWhiteSpace($SafeTeam)) {
    Write-Error "TeamName produces an empty file name after sanitizing."
    exit 1
}

$ProjectRoot = Resolve-ProjectRoot
$UProject = Join-Path $ProjectRoot "$GameName.uproject"
if (-not (Test-Path -LiteralPath $UProject)) {
    Write-Error "Missing project file: $UProject"
    exit 1
}

if ([string]::IsNullOrWhiteSpace($OutputDirectory)) {
    $OutputDirectory = Join-Path $ProjectRoot 'Saved\Packages'
}
else {
    $OutputDirectory = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
}

$ZipName = "${SafeTeam}_${GameName}.zip"
$ZipPath = Join-Path $OutputDirectory $ZipName
$ArchiveDir = Join-Path $OutputDirectory 'Win64Shipping'

$EngineRoot = $null
try {
    $EngineRoot = Resolve-EngineRoot -Explicit $EngineDir
}
catch {
    Write-Error "EngineDir path is invalid: $EngineDir"
    exit 1
}

$RunUat = $null
if ($EngineRoot) {
    if (-not (Test-RunUat -Root $EngineRoot)) {
        Write-Error "RunUAT.bat not found under EngineDir: $EngineRoot\Engine\Build\BatchFiles\RunUAT.bat"
        exit 1
    }
    $RunUat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
}

# One argv element each (call operator). Quoting is only for the printed command line.
$UatArgs = @(
    'BuildCookRun'
    "-project=$UProject"
    '-noP4'
    '-platform=Win64'
    '-clientconfig=Shipping'
    '-serverconfig=Shipping'
    '-cook'
    '-build'
    '-stage'
    '-pak'
    '-archive'
    "-archivedirectory=$ArchiveDir"
    '-utf8output'
)

function Format-UatCommandLine {
    param(
        [string]$Bat,
        [string[]]$ArgList
    )
    $parts = foreach ($a in $ArgList) {
        if ($a -match '[\s"]') {
            '"{0}"' -f ($a -replace '"', '\"')
        }
        else {
            $a
        }
    }
    '"{0}" {1}' -f $Bat, ($parts -join ' ')
}

Write-Step "ProjectRoot     = $ProjectRoot"
Write-Step "UProject        = $UProject"
Write-Step "TeamName        = $TeamName"
Write-Step "Zip             = $ZipPath"
Write-Step "ArchiveDir      = $ArchiveDir"
Write-Step "MaxZipBytes     = $MaxZipBytes"
Write-Step "Required loose CSV (D9):"
foreach ($rel in $RequiredLooseCsv) {
    Write-Step "  Content/$rel"
}

if (-not $RunUat) {
    Write-Step 'EngineDir       = (not set)'
    Write-Step 'REQUIREMENT: pass -EngineDir <UE5.8 root> or set env UE_ENGINE_DIR.'
    Write-Step 'Expected file: <EngineDir>\Engine\Build\BatchFiles\RunUAT.bat'
    $candidate = 'C:\Program Files\Epic Games\UE_5.8'
    if (Test-RunUat -Root $candidate) {
        Write-Step "Candidate found (NOT used automatically): $candidate"
        Write-Step "Re-run with: -EngineDir `"$candidate`""
    }
    if (-not $DryRun) {
        Write-Error 'Cannot package without EngineDir / UE_ENGINE_DIR.'
        exit 1
    }
}
else {
    Write-Step "EngineDir       = $EngineRoot"
    Write-Step "RunUAT          = $RunUat"
}

$CommandLine = if ($RunUat) {
    Format-UatCommandLine -Bat $RunUat -ArgList $UatArgs
}
else {
    Format-UatCommandLine -Bat '<EngineDir>\Engine\Build\BatchFiles\RunUAT.bat' -ArgList $UatArgs
}

Write-Step 'Exact RunUAT command:'
Write-Host $CommandLine

if (Test-Path -LiteralPath $ZipPath) {
    Write-Step "Existing zip will NOT be deleted: $ZipPath"
    if (-not $DryRun) {
        Write-Error "Refusing to overwrite existing zip: $ZipPath"
        exit 1
    }
}

if ($DryRun) {
    Write-Step 'DryRun: no BuildCookRun, no zip, no D9 verification.'
    Write-Step 'After a real package this script would:'
    Write-Step "  1. Run the command above"
    Write-Step "  2. Zip the archive folder contents to $ZipPath"
    Write-Step '  3. Reject the zip if size > 1 GB'
    Write-Step '  4. Verify D9 loose CSVs inside the zip, then report success'
    exit 0
}

# Refuse stale staged content so the next zip cannot silently mix builds.
if (Test-Path -LiteralPath $ArchiveDir) {
    $existingArchive = @(Get-ChildItem -LiteralPath $ArchiveDir -Force)
    if ($existingArchive.Count -gt 0) {
        Write-Error "Refusing to reuse non-empty archive directory: $ArchiveDir"
        exit 1
    }
}

Write-Step "Creating output directory (idempotent): $OutputDirectory"
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
Write-Step "Creating archive directory (idempotent): $ArchiveDir"
New-Item -ItemType Directory -Force -Path $ArchiveDir | Out-Null

Write-Step 'Starting BuildCookRun (Win64 Shipping, stage, pak, archive)...'
# Call operator keeps each arg intact (Start-Process -ArgumentList array quoting is unreliable).
& $RunUat @UatArgs
$uatExit = $LASTEXITCODE
if ($uatExit -ne 0) {
    Write-Error "RunUAT failed with exit code $uatExit"
    exit $uatExit
}
Write-Step 'BuildCookRun finished.'

if (-not (Test-Path -LiteralPath $ArchiveDir)) {
    Write-Error "Archive directory missing after UAT: $ArchiveDir"
    exit 1
}

$staged = @(Get-ChildItem -LiteralPath $ArchiveDir -Force -ErrorAction SilentlyContinue)
if ($staged.Count -eq 0) {
    Write-Error "Archive directory is empty: $ArchiveDir"
    exit 1
}

Write-Step "Zipping archive contents -> $ZipPath"
# Compress the contents (not the parent folder name) so the zip is ready to unpack and run.
Push-Location $ArchiveDir
try {
    Compress-Archive -Path * -DestinationPath $ZipPath -CompressionLevel Optimal
}
finally {
    Pop-Location
}

$zipInfo = Get-Item -LiteralPath $ZipPath
Write-Step ("Zip size: {0:N0} bytes ({1:N2} MB)" -f $zipInfo.Length, ($zipInfo.Length / 1MB))
if ($zipInfo.Length -gt $MaxZipBytes) {
    Write-Error ("Zip exceeds 1 GB limit ({0:N0} bytes). Leaving file in place; not reporting success." -f $zipInfo.Length)
    exit 1
}

Test-D9LooseCsvInZip -ZipPath $ZipPath -RequiredRelative $RequiredLooseCsv

Write-Step "SUCCESS: $ZipPath"
exit 0
