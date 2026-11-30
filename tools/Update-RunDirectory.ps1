[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/windows-root',
    [string]$Configuration = 'Release',
    [string]$RuntimeDirectory = 'bin',
    [string]$Destination = 'bin'
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot
function Resolve-ProjectPath([string]$Path) {
    if ([IO.Path]::IsPathRooted($Path)) { return [IO.Path]::GetFullPath($Path) }
    return [IO.Path]::GetFullPath((Join-Path $projectRoot $Path))
}
$buildPath = Join-Path (Resolve-ProjectPath $BuildDirectory) $Configuration
$runtimePath = Resolve-ProjectPath $RuntimeDirectory
$targetPath = Resolve-ProjectPath $Destination
New-Item -ItemType Directory -Path $targetPath -Force | Out-Null
$script:updated = 0
function FileHash([string]$Path) { $stream=[IO.File]::OpenRead($Path); $hash=[Security.Cryptography.SHA256]::Create(); try { return [BitConverter]::ToString($hash.ComputeHash($stream)) } finally { $stream.Dispose(); $hash.Dispose() } }
function Copy-Changed([string]$Source, [string]$Relative) {
    $target = Join-Path $targetPath $Relative
    if ((Test-Path -LiteralPath $target) -and
        (FileHash $Source) -eq (FileHash $target)) { return }
    New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
    Copy-Item -LiteralPath $Source -Destination $target -Force -ErrorAction Stop
    $script:updated++
}
# Deploy only application-owned files. Never mirror/delete or overwrite personal data.
if (!(Test-Path -LiteralPath (Join-Path $targetPath 'styles.qss'))) {
    Copy-Changed (Join-Path $projectRoot 'styles.qss') 'styles.qss'
}
if (Test-Path -LiteralPath $runtimePath) {
    foreach ($file in Get-ChildItem -LiteralPath $runtimePath -File -Recurse) {
        $relative = $file.FullName.Substring($runtimePath.Length + 1)
        if ($relative -match '^(profiles|cache-sync|fonts\\local)[\\/]' -or
            $file.Name -in @('settings.json','favorites.json','lookup-cache.json') -or
            $file.Extension -in @('.sqlite','.db','.log','.pdb') -or
            $file.Name -match '\.(sqlite|db)-(wal|shm)$') { continue }
        if ($file.Extension -eq '.dll' -or $relative -match '^(fonts|third-party-licenses)[\\/]' -or
            $file.Name -in @('qt.conf','settings.example.json','LICENSE','QT-NOTICES.md')) {
            Copy-Changed $file.FullName $relative
        }
    }
}
foreach ($name in @('MyDictQt.exe','MyDictTool.exe')) {
    $source = Join-Path $buildPath $name
    if (!(Test-Path -LiteralPath $source)) { throw "Missing build output: $source" }
    Copy-Changed $source $name
}
Write-Output "Run directory: $targetPath; updated files: $script:updated"
