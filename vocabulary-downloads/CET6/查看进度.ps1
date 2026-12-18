$log = Join-Path $PSScriptRoot 'import-progress.log'
$stream = [IO.File]::Open($log, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
$reader = [IO.StreamReader]::new($stream, [Text.Encoding]::GetEncoding(936), $true)
try {
    $initial = $reader.ReadToEnd()
    [IO.File]::WriteAllText((Join-Path $PSScriptRoot 'import-progress.utf8.log'), $initial, [Text.UTF8Encoding]::new($true))
    $initial -split '\r?\n' | Select-Object -Last 20
    while ($true) {
        $line = $reader.ReadLine()
        if ($null -ne $line) {
            Write-Output $line
            [IO.File]::AppendAllText((Join-Path $PSScriptRoot 'import-progress.utf8.log'), $line + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
        } else {
            Start-Sleep -Milliseconds 500
        }
    }
} finally {
    $reader.Dispose()
}
