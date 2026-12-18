param(
    [Parameter(Mandatory=$true)][string]$WordList,
    [ValidateSet('TeleAI','DeepSeek')][string]$Provider = 'TeleAI',
    [ValidateRange(1,32)][int]$Concurrency = 6,
    [ValidateRange(0,300000)][int]$DelayMs = 500,
    [ValidateRange(0,5)][int]$Retries = 2,
    [ValidateRange(0,2147483647)][int]$Limit = 0,
    [string]$DataDir,
    [string]$LogPath,
    [string]$FailedPath,
    [switch]$Favorite,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
if (!$DataDir) { $DataDir = Join-Path $PSScriptRoot '../bin' }
$inputPath = (Resolve-Path -LiteralPath $WordList).Path
$dataPath = (Resolve-Path -LiteralPath $DataDir).Path
$exe = Join-Path $dataPath 'MyDictTool.exe'
if (!(Test-Path -LiteralPath $exe)) { throw "Missing executable: $exe" }
if (!(Test-Path -LiteralPath (Join-Path $dataPath 'settings.json'))) { throw 'Missing settings.json' }
if (!$LogPath) { $LogPath = Join-Path (Split-Path $inputPath) ('batch-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log') }
$LogPath = [IO.Path]::GetFullPath($LogPath)
if (!$FailedPath) { $FailedPath = [IO.Path]::ChangeExtension($LogPath,'failed.txt') }
$FailedPath = [IO.Path]::GetFullPath($FailedPath)
if ($LogPath -eq $inputPath -or $LogPath -eq $FailedPath) { throw 'Choose distinct input and output paths.' }
$seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$words = [Collections.Generic.List[string]]::new()
foreach ($line in [IO.File]::ReadAllLines($inputPath, [Text.Encoding]::UTF8)) {
    $word = $line.Trim().TrimStart([char]0xfeff)
    if (!$word -or $word.StartsWith('#')) { continue }
    $word = $word -replace '^\s*\d+\s*[,\uFF0C.\u3001]\s*', ''
    $word = ($word -split '[\[\t]', 2)[0].Trim()
    $word = $word.Replace([char]0x2019,[char]39) -replace '\s+', ' '
    if ($word -cnotmatch "^(?=.*[A-Za-z])[A-Za-z0-9 '&.,/()?!-]+$") { throw "Invalid word line: $line" }
    if ($seen.Add($word)) { $words.Add($word) }
}
if (!$words.Count) { throw 'Word list is empty.' }
$temp = [IO.Path]::GetTempFileName()
$writer = $null
$process = $null
try {
    $numbered = for ($i=0; $i -lt $words.Count; $i++) { '{0}, {1}' -f ($i+1), $words[$i] }
    [IO.File]::WriteAllLines($temp, [string[]]$numbered, [Text.UTF8Encoding]::new($false))
    $arguments = @('--data-dir', $dataPath, '--import-wordbook', $temp, '--ai-provider', $Provider,
        '--skip-existing', '--concurrency', "$Concurrency", '--delay-ms', "$DelayMs", '--retries', "$Retries", '--limit', "$Limit")
    if (!$Favorite) { $arguments += '--cache-only' }
    if ($DryRun) { $arguments += '--dry-run' }
    else {
        $arguments += @('--failed-file', $FailedPath)
        Write-Host "Failed words: $FailedPath"
    }
    $info = [Diagnostics.ProcessStartInfo]::new()
    $info.FileName = $exe
    $info.WorkingDirectory = $dataPath
    $info.Arguments = ($arguments | ForEach-Object { '"' + $_.Replace('"','\"') + '"' }) -join ' '
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.EnvironmentVariables['QT_FORCE_STDERR_LOGGING'] = '1'
    $info.RedirectStandardError = $true
    $info.RedirectStandardOutput = $true
    $info.StandardErrorEncoding = [Text.Encoding]::GetEncoding(936)
    $info.StandardOutputEncoding = [Text.Encoding]::GetEncoding(936)
    $writer = [IO.StreamWriter]::new($LogPath, $false, [Text.UTF8Encoding]::new($true))
    $writer.AutoFlush = $true
    Write-Host "Provider: $Provider | Words: $($words.Count) | Concurrency: $Concurrency"
    Write-Host "UTF-8 log: $LogPath"
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $info
    [void]$process.Start()
    $output = $process.StandardOutput.ReadToEndAsync()
    while ($null -ne ($line = $process.StandardError.ReadLine())) {
        Write-Host $line
        $writer.WriteLine($line)
        if ($line -match '\[(\d+)/(\d+)\]') {
            $done=[int]$Matches[1]; $total=[int]$Matches[2]
            Write-Progress -Activity 'Batch dictionary lookup' -Status "$done / $total" -PercentComplete (100*$done/$total)
        }
    }
    $process.WaitForExit()
    $extra = $output.GetAwaiter().GetResult()
    if ($extra) { Write-Host $extra; $writer.Write($extra) }
    $code = $process.ExitCode
    $writer.WriteLine("Exit code: $code")
    Write-Host "Exit code: $code (0=success, 1=stopped, 2=some queries failed)"
} finally {
    if ($process) {
        if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
        $process.Dispose()
    }
    if ($writer) { $writer.Dispose() }
    Remove-Item -LiteralPath $temp -ErrorAction SilentlyContinue
    Write-Progress -Activity 'Batch dictionary lookup' -Completed
}
exit $code
