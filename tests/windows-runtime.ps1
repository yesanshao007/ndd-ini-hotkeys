# Run in a fresh Windows CI job for one Qt major. Extract but never install Ndd.
param([Parameter(Mandatory)][ValidateSet('5', '6')][string] $Qt)
$ErrorActionPreference = 'Stop'
$build = (Resolve-Path "$PSScriptRoot\..\build\qt$Qt").Path
$base = 'https://github.com/cxasm/notepad--/releases/download'
$temp = Join-Path $env:RUNNER_TEMP "ndd-qt$Qt"
New-Item -ItemType Directory -Path $temp | Out-Null

function Get-CheckedFile($url, $path, $sha256) {
    Invoke-WebRequest $url -OutFile $path -MaximumRetryCount 2
    if ((Get-FileHash $path -Algorithm SHA256).Hash -ne $sha256) {
        throw "Unexpected SHA-256 for $url"
    }
}

function Test-HostLoad($dir) {
    $process = Start-Process "$dir\Notepad--.exe" -WorkingDirectory $dir -PassThru
    try {
        $deadline = [DateTime]::UtcNow.AddSeconds(30)
        do {
            Start-Sleep -Milliseconds 500
            $process.Refresh()
            if ($process.HasExited) { throw "Ndd exited with code $($process.ExitCode)" }
            if ($process.MainWindowHandle -ne [IntPtr]::Zero -and
                $process.Modules.FileName -contains "$dir\plugin\ndd_ini_hotkeys.dll") {
                if ($process.WaitForExit(1000)) { throw 'Ndd exited during plugin startup' }
                Write-Host "Notepad--.exe loaded the Qt $Qt plugin from $dir\plugin"
                return
            }
        } while ([DateTime]::UtcNow -lt $deadline)
        throw 'Ndd did not open a window and load the plugin'
    } finally {
        if (!$process.HasExited) {
            [void]$process.CloseMainWindow()
            if (!$process.WaitForExit(5000)) { $process.Kill() }
        }
    }
}

function Test-Runtime($dir, [switch] $StartHost) {
    Write-Host "Testing $dir"
    Copy-Item "$build\ndd_smoke.exe" $dir
    Copy-Item "$build\ndd_ini_hotkeys.dll" "$dir\plugin\ndd_ini_hotkeys.dll"
    $env:QT_PLUGIN_PATH = $dir
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = "$dir\platforms"
    Push-Location $dir
    try {
        & .\ndd_smoke.exe
        if ($LASTEXITCODE -ne 0) { throw "Runtime test failed ($LASTEXITCODE)" }
        if ($StartHost) { Test-HostLoad $dir }
    } finally {
        Pop-Location
    }
}

# Keep the build kit off the runtime search path.
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Get-CheckedFile 'https://github.com/dscharrer/innoextract/releases/download/1.9/innoextract-1.9-windows.zip' `
    "$temp\inno.zip" '6989342c9b026a00a72a38f23b62a8e6a22cc5de69805cf47d68ac2fec993065'
Expand-Archive "$temp\inno.zip" -DestinationPath "$temp\inno"

if ($Qt -eq '6') {
    $installer = 'Notepad--v3.9.4-plugin-qt6-Installer.exe'
    $hash = 'd8dec51c534a460514f7c89801e79b6c7ea48ae43479cfd67657c4464e8e7b47'
} else {
    $installer = 'Notepad--v3.9.4-plugin-Installer.exe'
    $hash = '2666c7d20cb26c75a71a56d2ecb094c356c3b1f4a499b8fee7495f01640bcd2f'
}
Get-CheckedFile "$base/notepad-v3.9.4/$installer" "$temp\$installer" $hash
& "$temp\inno\innoextract.exe" -s -d "$temp\3.9.4" "$temp\$installer"
if ($LASTEXITCODE -ne 0) { throw "Cannot extract $installer" }
Test-Runtime "$temp\3.9.4\app" -StartHost

if ($Qt -eq '5') {
    $versions = [ordered]@{
        '3.9.3' = 'd4d40d691499582af426153e1ec5891547fe73a722b69fa00ef8f0429fe702df'
        '3.9.2' = '68e95ba7b5f97e98e60ef571ecd8a1e99f7a88052e99cabc4bf25eb7b1eae910'
    }
    foreach ($v in $versions.Keys) {
        $name = "Notepad--v$v-win10-portable"
        Get-CheckedFile "$base/notepad-v$v/$name.zip" "$temp\$name.zip" $versions[$v]
        Expand-Archive "$temp\$name.zip" -DestinationPath $temp
        Test-Runtime "$temp\$name"
    }
}
