# Shared build helpers, dot-sourced by every build script:   . "$PSScriptRoot\build_common.ps1"
#
# One toolchain setup and one incremental compile (after ProjektZ's build_common.ps1): a source is
# compiled only when its object is missing, older than the source, or older than the newest header
# it can see; a changed flag set rebuilds its folder. Never run two builds into one folder at once.

$script:Root = Split-Path -Parent $PSScriptRoot

# /WX: a warning fails the build, so it is met where it is made.
$script:FlagsO2 = '/O2 /EHsc /std:c++17 /utf-8 /W3 /WX /permissive- /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS'

function Import-VcVars {
    if ($env:GEORUSH_VCVARS -eq '1') { return }
    $vs = 'H:\Program Files\Microsoft Visual Studio\2022\Community'
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) { $p = & $vswhere -latest -products * -property installationPath; if ($p) { $vs = $p } }
    $vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
    if (-not (Test-Path $vcvars)) { throw "vcvars64.bat not found at $vcvars" }
    foreach ($line in (cmd /c "`"$vcvars`" >nul 2>&1 && set")) {
        $i = $line.IndexOf('=')
        if ($i -gt 0) { [Environment]::SetEnvironmentVariable($line.Substring(0, $i), $line.Substring($i + 1), 'Process') }
    }
    $env:GEORUSH_VCVARS = '1'
}

function Get-NewestStamp([string[]]$Patterns) {
    $newest = [datetime]::MinValue
    foreach ($p in $Patterns) {
        foreach ($f in Get-ChildItem -Path (Join-Path $Root $p) -File -ErrorAction SilentlyContinue) {
            if ($f.LastWriteTimeUtc -gt $newest) { $newest = $f.LastWriteTimeUtc }
        }
    }
    return $newest
}

function Get-Sources([string[]]$Patterns) {
    $list = @()
    foreach ($p in $Patterns) { $list += Get-ChildItem -Path (Join-Path $Root $p) -File | ForEach-Object { $_.FullName } }
    return $list
}

# Compiles the stale ones among $Sources into $ObjDir with one cl /MP call; returns every object path.
# $Headers are the patterns whose newest file makes every object stale.
function Invoke-Compile {
    param([string[]]$Sources, [string]$ObjDir, [string]$Flags, [string[]]$Headers)
    $dir = Join-Path $Root $ObjDir
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $flagFile = Join-Path $dir 'flags.txt'
    $all = -not (Test-Path $flagFile) -or ((Get-Content $flagFile -Raw).Trim() -ne $Flags)
    $stamp = Get-NewestStamp $Headers
    $objs = @(); $stale = @()
    foreach ($s in $Sources) {
        $o = Join-Path $dir ([IO.Path]::GetFileNameWithoutExtension($s) + '.obj')
        $objs += $o
        if ($all -or -not (Test-Path $o)) { $stale += $s; continue }
        $ot = (Get-Item $o).LastWriteTimeUtc
        if ((Get-Item $s).LastWriteTimeUtc -gt $ot -or $stamp -gt $ot) { $stale += $s }
    }
    if ($stale.Count -gt 0) {
        Import-VcVars
        $rsp = Join-Path $dir 'compile.rsp'
        $text = "/nologo /MP /c $Flags /I `"$Root\src`" /Fo`"$dir\\`"`r`n" + (($stale | ForEach-Object { "`"$_`"" }) -join "`r`n")
        [IO.File]::WriteAllText($rsp, $text, [Text.Encoding]::ASCII)
        $sw = [Diagnostics.Stopwatch]::StartNew()
        $out = & cl.exe "@$rsp" 2>&1
        if ($LASTEXITCODE -ne 0) {
            $out | ForEach-Object { "$_" } | Where-Object { $_ -match ': (fatal )?error|: warning C' } |
                Select-Object -First 25 | ForEach-Object { Write-Host $_ }
            throw "compile failed in $ObjDir"
        }
        Set-Content -Path $flagFile -Value $Flags -Encoding ascii
        Write-Host ("  {0}: compiled {1} of {2} in {3:N1} s" -f $ObjDir, $stale.Count, $Sources.Count, $sw.Elapsed.TotalSeconds)
    }
    return $objs
}

# Links only when an object is newer than the exe or the inputs changed.
function Invoke-Link {
    param([string[]]$Objects, [string]$Exe, [string[]]$Libs = @(), [string]$Flags = '')
    $exePath = Join-Path $Root $Exe
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $exePath) | Out-Null
    $rsp = $exePath + '.rsp'
    $pre = if ($Flags) { "$Flags " } else { '' }
    $text = "/nologo $pre/OUT:`"$exePath`"`r`n" + (($Objects + $Libs | ForEach-Object { "`"$_`"" }) -join "`r`n")
    if ((Test-Path $exePath) -and (Test-Path $rsp) -and ([IO.File]::ReadAllText($rsp) -eq $text)) {
        $et = (Get-Item $exePath).LastWriteTimeUtc
        $stale = $false
        foreach ($o in $Objects) { if (-not (Test-Path $o) -or (Get-Item $o).LastWriteTimeUtc -gt $et) { $stale = $true; break } }
        if (-not $stale) { return }
    }
    Import-VcVars
    [IO.File]::WriteAllText($rsp, $text, [Text.Encoding]::ASCII)
    $out = & link.exe "@$rsp" 2>&1
    if ($LASTEXITCODE -ne 0) { $out | Select-Object -First 20 | ForEach-Object { Write-Host $_ }; throw "link failed for $Exe" }
}

# The pure layers: the rules (src\sim) and the look (src\view), which only reads the rules.
function Get-SimObjects {
    $sim = Invoke-Compile -Sources (Get-Sources 'src\sim\*.cpp') -ObjDir 'build\obj\sim' -Flags $FlagsO2 -Headers @('src\sim\*.h')
    $view = Invoke-Compile -Sources (Get-Sources 'src\view\*.cpp') -ObjDir 'build\obj\view' -Flags $FlagsO2 `
        -Headers @('src\sim\*.h', 'src\view\*.h')
    @($sim) + @($view)
}
