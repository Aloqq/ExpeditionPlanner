# One-command Release x64 build script for ExpeditionPlanner.
# Automatically locates Visual Studio MSBuild and selects the installed MSVC toolset.
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [switch]$Test
)

$ErrorActionPreference = 'Stop'
$repoRoot = $PSScriptRoot

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) {
    throw 'Visual Studio Installer (vswhere.exe) not found. Install Visual Studio with "Desktop development with C++".'
}

$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw 'Visual Studio with C++ x64 build tools not found.'
}

$msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\amd64\MSBuild.exe'
if (!(Test-Path -LiteralPath $msbuild)) {
    $msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\MSBuild.exe'
}
if (!(Test-Path -LiteralPath $msbuild)) {
    throw "MSBuild.exe not found under $vsPath"
}

# Detect best available MSVC platform toolset (prefer v145 from vcxproj, fall back to v143).
$toolset = $null
foreach ($candidate in @('v145', 'v143')) {
    $found = Get-ChildItem -Path (Join-Path $vsPath 'MSBuild\Microsoft\VC') -Directory -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -eq $candidate -and $_.Parent.Name -eq 'PlatformToolsets' } |
        Select-Object -First 1
    if ($found) {
        $toolset = $candidate
        break
    }
}

$msbuildArgs = @(
    (Join-Path $repoRoot 'ExpeditionPlanner.sln'),
    "/p:Configuration=$Configuration",
    '/p:Platform=x64',
    '/m',
    '/nologo'
)
if ($toolset) {
    Write-Host "Using PlatformToolset: $toolset"
    $msbuildArgs += "/p:PlatformToolset=$toolset"
}

& $msbuild @msbuildArgs
if ($LASTEXITCODE -ne 0) {
    throw "MSBuild failed with exit code $LASTEXITCODE."
}

$dllPath = Join-Path $repoRoot "x64\$Configuration\Plugins\ExpeditionPlanner\ExpeditionPlanner.dll"
Write-Host "Built: $dllPath"

if ($Test) {
    if ($Configuration -ne 'Release') {
        throw 'Offline tests require -Configuration Release.'
    }
    $devShell = Join-Path $vsPath 'Common7\Tools\Launch-VsDevShell.ps1'
    if (!(Test-Path -LiteralPath $devShell)) {
        throw "Launch-VsDevShell.ps1 not found under $vsPath"
    }
    & $devShell -Arch amd64 -SkipAutomaticLocation | Out-Null
    & (Join-Path $repoRoot 'tests\Run.ps1')
    if ($LASTEXITCODE -ne 0) {
        throw "Tests failed with exit code $LASTEXITCODE."
    }
    Write-Host 'All offline tests passed.'
}
