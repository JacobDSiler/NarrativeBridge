<#
.SYNOPSIS
    Builds a clean, source-only Narrative Bridge zip ready for Fab submission.

.DESCRIPTION
    Fab compiles code plugins with Epic's own toolchain, so the submission zip must
    contain SOURCE ONLY -- no Binaries, no Intermediate, no build artefacts. This
    script copies the plugin, strips everything that must not ship, verifies the
    result, and zips it.

    The verification pass is the important part. Two of the excluded files are not
    merely untidy:

      * NarrativeBridge_ProjectContext.md contains the shared AI worker API key in
        plaintext, a Firebase project id, and the developer's Windows username.
      * LaunchGuide_MarketingAndScreenshots.md is an internal go-to-market plan
        including draft first-person forum posts.

    Shipping either to customers would be a genuine incident, so the script fails
    loudly rather than quietly producing a zip.

.PARAMETER PluginDir
    Plugin root (the folder containing the .uplugin). Defaults to the plugin
    directory two levels above this script.

.PARAMETER OutDir
    Where to write the zip. Defaults to <PluginDir>\..\..\Build.

.PARAMETER SkipVerify
    Skip the safety checks. Provided for debugging only -- do not use for a real
    submission.

.EXAMPLE
    .\Package-ForFab.ps1
    .\Package-ForFab.ps1 -OutDir D:\Submissions
#>

[CmdletBinding()]
param(
    [string] $PluginDir,
    [string] $OutDir,
    [switch] $SkipVerify
)

$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------------------
# Resolve paths
# ---------------------------------------------------------------------------

if (-not $PluginDir) {
    $PluginDir = Split-Path -Parent $PSScriptRoot
}
$PluginDir = (Resolve-Path $PluginDir).Path

$uplugin = Get-ChildItem -Path $PluginDir -Filter '*.uplugin' -File | Select-Object -First 1
if (-not $uplugin) {
    throw "No .uplugin found in $PluginDir. Point -PluginDir at the plugin root."
}

$PluginName = [System.IO.Path]::GetFileNameWithoutExtension($uplugin.Name)
$descriptor = Get-Content $uplugin.FullName -Raw | ConvertFrom-Json
$Version = $descriptor.VersionName
$EngineVersion = $descriptor.EngineVersion

if (-not $OutDir) {
    $OutDir = Join-Path (Split-Path -Parent (Split-Path -Parent $PluginDir)) 'Build'
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$StageRoot = Join-Path $env:TEMP "NBFabStage_$([Guid]::NewGuid().ToString('N').Substring(0,8))"
$StageDir  = Join-Path $StageRoot $PluginName
$ZipName   = "{0}_v{1}_UE{2}.zip" -f $PluginName, $Version, $EngineVersion
$ZipPath   = Join-Path $OutDir $ZipName

Write-Host ""
Write-Host "Narrative Bridge - Fab packaging" -ForegroundColor Cyan
Write-Host "  Plugin  : $PluginDir"
Write-Host "  Version : $Version  (engine $EngineVersion)"
Write-Host "  Output  : $ZipPath"
Write-Host ""

# ---------------------------------------------------------------------------
# What must never ship
# ---------------------------------------------------------------------------

# Build artefacts and IDE state. Epic rebuilds from source, so these are dead
# weight at best; Binaries in particular will fail submission.
$ExcludedDirs = @(
    'Binaries', 'Build', 'Intermediate', 'Saved', 'DerivedDataCache',
    '.git', '.vs', '.idea', '.vscode', '.claude', '__pycache__', 'node_modules'
)

# Internal documents and local state.
$ExcludedFiles = @(
    'NarrativeBridge_ProjectContext.md',                 # contains the API key
    'LaunchGuide_MarketingAndScreenshots.md',            # internal GTM plan
    '.gitignore', '.gitattributes', '.DS_Store', 'Thumbs.db'
)

$ExcludedPatterns = @(
    '*.bak', '*.bak_*', '*.tmp', '*.log', '*.pdb', '*.suo', '*.user',
    '*.sln', '*.vcxproj', '*.vcxproj.filters', '*.opendb', '*.sdf'
)

# ---------------------------------------------------------------------------
# Stage
# ---------------------------------------------------------------------------

Write-Host "Staging..." -ForegroundColor Yellow
New-Item -ItemType Directory -Force -Path $StageDir | Out-Null

$copied = 0
$skipped = 0

Get-ChildItem -Path $PluginDir -Recurse -File | ForEach-Object {
    $rel = $_.FullName.Substring($PluginDir.Length).TrimStart('\', '/')
    $segments = $rel -split '[\\/]'

    # Directory exclusions apply at any depth.
    foreach ($seg in $segments) {
        if ($ExcludedDirs -contains $seg) { $script:skipped++; return }
    }
    if ($ExcludedFiles -contains $_.Name) { $script:skipped++; return }
    foreach ($pat in $ExcludedPatterns) {
        if ($_.Name -like $pat) { $script:skipped++; return }
    }

    $dest = Join-Path $StageDir $rel
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
    Copy-Item $_.FullName -Destination $dest -Force
    $script:copied++
}

Write-Host "  $copied file(s) staged, $skipped excluded."

# ---------------------------------------------------------------------------
# Verify
# ---------------------------------------------------------------------------

$problems = @()
$warnings = @()

if (-not $SkipVerify) {
    Write-Host ""
    Write-Host "Verifying..." -ForegroundColor Yellow

    # --- Required structure (Fab mandates all four) ---
    foreach ($required in @('Source', 'Config', 'Content', 'Resources')) {
        if (-not (Test-Path (Join-Path $StageDir $required))) {
            $problems += "Missing required folder: $required"
        }
    }
    if (-not (Test-Path (Join-Path $StageDir 'Resources\Icon128.png'))) {
        $problems += "Missing Resources\Icon128.png (the plugin browser tile)"
    }
    if (-not (Test-Path (Join-Path $StageDir 'Config\FilterPlugin.ini'))) {
        $warnings += "No Config\FilterPlugin.ini -- the Docs folder will be dropped from the distributed zip"
    }

    # --- Nothing that must not ship slipped through ---
    foreach ($banned in $ExcludedDirs) {
        $hits = Get-ChildItem -Path $StageDir -Recurse -Directory -Filter $banned -ErrorAction SilentlyContinue
        if ($hits) { $problems += "Excluded folder present in stage: $banned" }
    }
    foreach ($banned in $ExcludedFiles) {
        $hits = Get-ChildItem -Path $StageDir -Recurse -File -Filter $banned -ErrorAction SilentlyContinue
        if ($hits) { $problems += "Excluded file present in stage: $banned" }
    }

    # --- Secret scan. The whole reason this script exists. ---
    $secretPatterns = @{
        'nb_narrative_bridge'  = 'shared AI worker API key'
        'workers.dev'          = 'developer-operated worker URL'
        'sk-'                  = 'possible OpenAI key'
        'AIza'                 = 'possible Google API key'
        'C:\\Users\\'          = 'developer machine path'
    }
    foreach ($pat in $secretPatterns.Keys) {
        $hits = Get-ChildItem -Path $StageDir -Recurse -File -Include *.cpp,*.h,*.cs,*.ini,*.md,*.json,*.uplugin -ErrorAction SilentlyContinue |
                Select-String -SimpleMatch -Pattern $pat -List -ErrorAction SilentlyContinue
        if ($hits) {
            foreach ($h in $hits) {
                $rel = $h.Path.Substring($StageDir.Length).TrimStart('\')
                $warnings += ("{0} in {1}:{2}  [{3}]" -f $secretPatterns[$pat], $rel, $h.LineNumber, $pat)
            }
        }
    }

    # --- Path length. Fab caps at 170 characters. ---
    $longest = 0
    Get-ChildItem -Path $StageDir -Recurse -File | ForEach-Object {
        $len = $_.FullName.Substring($StageRoot.Length).TrimStart('\').Length
        if ($len -gt $longest) { $script:longest = $len }
        if ($len -gt 170) { $script:problems += "Path exceeds 170 chars: $($_.Name)" }
    }

    # --- Descriptor sanity ---
    if ($descriptor.PSObject.Properties.Name -contains 'MarketplaceURL') {
        $warnings += "MarketplaceURL is the legacy key. Fab reads FabURL instead."
    }
    if (-not ($descriptor.PSObject.Properties.Name -contains 'FabURL')) {
        $warnings += "No FabURL in the descriptor. Add it after the listing exists (com.epicgames.launcher://ue/Fab/product/<id>)."
    }
    if ($descriptor.EnabledByDefault -eq $true) {
        $warnings += "EnabledByDefault is true. Fab plugins install engine-wide, so this force-loads into every project on the machine."
    }
    foreach ($m in $descriptor.Modules) {
        if (-not ($m.PSObject.Properties.Name -contains 'PlatformAllowList') -and
            -not ($m.PSObject.Properties.Name -contains 'PlatformDenyList')) {
            $problems += "Module '$($m.Name)' has no PlatformAllowList or PlatformDenyList (Fab requires one)."
        }
    }

    Write-Host "  Longest relative path: $longest chars (limit 170)."
}

# ---------------------------------------------------------------------------
# Report
# ---------------------------------------------------------------------------

if ($warnings.Count -gt 0) {
    Write-Host ""
    Write-Host "WARNINGS ($($warnings.Count)):" -ForegroundColor Yellow
    $warnings | ForEach-Object { Write-Host "  - $_" -ForegroundColor Yellow }
}

if ($problems.Count -gt 0) {
    Write-Host ""
    Write-Host "BLOCKERS ($($problems.Count)):" -ForegroundColor Red
    $problems | ForEach-Object { Write-Host "  - $_" -ForegroundColor Red }
    Write-Host ""
    Write-Host "No zip written. Fix the blockers above, or pass -SkipVerify to override." -ForegroundColor Red
    Remove-Item -Recurse -Force $StageRoot -ErrorAction SilentlyContinue
    exit 1
}

# ---------------------------------------------------------------------------
# Zip
# ---------------------------------------------------------------------------

Write-Host ""
Write-Host "Compressing..." -ForegroundColor Yellow
if (Test-Path $ZipPath) { Remove-Item $ZipPath -Force }
Compress-Archive -Path $StageDir -DestinationPath $ZipPath -CompressionLevel Optimal

$sizeMb = [math]::Round((Get-Item $ZipPath).Length / 1MB, 2)
Remove-Item -Recurse -Force $StageRoot -ErrorAction SilentlyContinue

Write-Host ""
Write-Host "Done." -ForegroundColor Green
Write-Host "  $ZipPath  ($sizeMb MB)"
Write-Host ""
Write-Host "Before submitting, confirm by hand:" -ForegroundColor Cyan
Write-Host "  1. DocsURL and SupportURL both resolve. Reviewers click them."
Write-Host "  2. The Third-Party Software declaration is filed (you integrate four external APIs)."
Write-Host "  3. Listing copy does NOT claim 'no third-party dependencies' -- that would be false."
Write-Host "  4. EngineVersion matches the engine you built and tested against."
Write-Host ""
