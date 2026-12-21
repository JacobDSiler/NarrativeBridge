# New-PluginTree.ps1
# Creates the Narrative Bridge folder skeleton inside a UE project, ready to
# receive the restored source files. Run from anywhere.
#
#   .\New-PluginTree.ps1 -ProjectRoot "D:\Path\To\SkyBridge"
#
# Deliberately does NOT create a symlink. The July 2025-2026 setup symlinked the
# plugin in from the C: drive; when that drive was reset the plugin vanished from
# the game project too. Keep it inside the project this time.

param(
    [Parameter(Mandatory=$true)][string]$ProjectRoot
)

if (-not (Test-Path $ProjectRoot)) { throw "ProjectRoot not found: $ProjectRoot" }
if (-not (Get-ChildItem -Path $ProjectRoot -Filter *.uproject -File)) {
    Write-Warning "No .uproject found in $ProjectRoot - is this the project root?"
}

$plugin = Join-Path $ProjectRoot 'Plugins\NarrativeBridge'

$dirs = @(
    'Config'
    'Content'
    'Docs'
    'Source\NarrativeCore\Private'
    'Source\NarrativeCore\Public'
    'Source\NarrativeDialogueEditor\Private'
    'Source\NarrativeDialogueEditor\Public'
)

foreach ($d in $dirs) {
    $full = Join-Path $plugin $d
    New-Item -ItemType Directory -Force -Path $full | Out-Null
    Write-Host "  $full"
}

Write-Host ""
Write-Host "Plugin skeleton ready at: $plugin" -ForegroundColor Green
Write-Host ""

# Preserve the UHT-generated headers before anything can clean them away.
# These are the independent recovery path for the plugin's API surface.
$inc = Join-Path $ProjectRoot 'Intermediate\Build\Win64'
if (Test-Path $inc) {
    $stamp  = Get-Date -Format 'yyyyMMdd-HHmmss'
    $backup = Join-Path $ProjectRoot "_UHT_Backup_$stamp"
    $found  = Get-ChildItem -Path $inc -Recurse -Directory -ErrorAction SilentlyContinue |
              Where-Object { $_.Name -in @('NarrativeCore','NarrativeDialogueEditor') -and
                             $_.FullName -match '\\Inc\\' }
    if ($found) {
        New-Item -ItemType Directory -Force -Path $backup | Out-Null
        foreach ($f in $found) {
            $dest = Join-Path $backup $f.Name
            Copy-Item -Path $f.FullName -Destination $dest -Recurse -Force
            Write-Host "Backed up UHT headers: $($f.FullName)" -ForegroundColor Yellow
        }
        Write-Host ""
        Write-Host "UHT header backup: $backup" -ForegroundColor Green
        Write-Host "These contain every UCLASS/USTRUCT/UPROPERTY/UFUNCTION signature."
        Write-Host "Do not delete this folder, and do not Clean the project until the"
        Write-Host "plugin headers are restored."
    } else {
        Write-Warning "No NarrativeCore / NarrativeDialogueEditor UHT headers found under $inc"
        Write-Warning "If the project was cleaned since the plugin last built, this path is gone."
    }
} else {
    Write-Warning "No Intermediate\Build\Win64 in $ProjectRoot - nothing to back up."
}
