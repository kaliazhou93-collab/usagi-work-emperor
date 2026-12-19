param([Parameter(Mandatory=$true)][string]$GbdkRoot)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$work=Join-Path ([IO.Path]::GetTempPath()) ('usagi-rom-'+[Guid]::NewGuid().ToString('N'))
New-Item $work -ItemType Directory | Out-Null
Copy-Item "$root/src/tiles/*" -Destination $work
Push-Location $work
try {
    $sources=@("$root/src/game.c") + @(Get-ChildItem -Filter '*.c' | ForEach-Object FullName)
    & "$GbdkRoot/bin/lcc.exe" '-I.' '-Wm-yC' '-Wm-yt0x19' '-Wm-yo16' '-Wm-ynUSAGIWORK' '-Wl-m' -o usagi.gbc @sources
    if($LASTEXITCODE){throw 'Cartridge build failed'}
    py "$root/src/package.py" $work
    if($LASTEXITCODE){throw 'Preview packaging failed'}
} finally {Pop-Location}
