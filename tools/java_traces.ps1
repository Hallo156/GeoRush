# Reference runs from the Java original.
#
# Copies legacy/java into build/legacy-trace, swaps only its input/output for stubs (no windows,
# no audio, seeded random streams for attacks and enemies), compiles it with the installed JDK and
# plays seeded random inputs through every level. The C++ port must reproduce every hash.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\java_traces.ps1          writes tests\golden
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\java_traces.ps1 -Check   regenerates into build\ and compares
param(
    [switch]$Check,
    [int]$Runs = 3,
    [int]$Steps = 300
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root 'build\legacy-trace'
$legacy = Join-Path $root 'legacy\java'
$golden = Join-Path $root 'tests\golden'

$javac = (Get-Command javac -ErrorAction Stop).Source
$java = (Get-Command java -ErrorAction Stop).Source

if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force (Join-Path $work 'src') | Out-Null

# Sources, minus the classes the stubs replace and the menu entry point.
$skip = @('Main.java', 'FrameGen\FrameGet.java', 'FrameGen\GameFrame.java', 'FrameGen\LeftPanel.java',
          'FrameGen\RightPanel.java', 'Thread\MusicPlayer.java')
$srcRoot = Join-Path $legacy 'src'
Get-ChildItem $srcRoot -Recurse -Filter *.java | ForEach-Object {
    $rel = $_.FullName.Substring($srcRoot.Length + 1)
    if ($skip -notcontains $rel) {
        $dst = Join-Path (Join-Path $work 'src') $rel
        New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
        Copy-Item $_.FullName $dst
    }
}
Copy-Item -Recurse -Force (Join-Path $PSScriptRoot 'legacy-trace\stubs\*') (Join-Path $work 'src')
Copy-Item (Join-Path $PSScriptRoot 'legacy-trace\TraceMain.java') (Join-Path $work 'src\gameGen')
Copy-Item (Join-Path $PSScriptRoot 'legacy-trace\TraceRng.java') (Join-Path $work 'src\gameGen')

function Edit-Source([string]$rel, [string]$from, [string]$to, [int]$expect) {
    $path = Join-Path (Join-Path $work 'src') $rel
    $text = [System.IO.File]::ReadAllText($path)
    $count = ([regex]::Matches($text, [regex]::Escape($from))).Count
    if ($count -ne $expect) { throw "$rel`: expected $expect x '$from', found $count" }
    [System.IO.File]::WriteAllText($path, $text.Replace($from, $to))
}
Edit-Source 'MoveAbleObject\AttackBlock.java' 'rand.nextInt' 'gameGen.TraceRng.attack.nextInt' 18
Edit-Source 'MoveAbleObject\MultiEnemy.java' 'new Random()' 'gameGen.TraceRng.enemy' 1
Edit-Source 'Lists\FrameList.java' 'for(Frame frame: list)' 'for(FrameGen.GameFrame frame: list)' 1

Copy-Item -Recurse (Join-Path $legacy 'data') (Join-Path $work 'data')
Copy-Item (Join-Path $root 'data\font\his-toung.ttf') (Join-Path $work 'data\Other')

$classes = Join-Path $work 'classes'
$files = Get-ChildItem (Join-Path $work 'src') -Recurse -Filter *.java | ForEach-Object FullName
& $javac -nowarn -encoding UTF-8 -d $classes @files
if ($LASTEXITCODE -ne 0) { throw 'javac failed' }

$out = if ($Check) { Join-Path $work 'out' } else { $golden }
if (-not $Check -and (Test-Path $golden)) { Remove-Item (Join-Path $golden '*.trace') -ErrorAction SilentlyContinue }
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $work
try {
    # The original prints a stack trace for its missing window icon and the like; stderr passes through.
    $ErrorActionPreference = 'Continue'
    & $java '-Djava.awt.headless=true' -cp $classes gameGen.TraceMain $out $Runs $Steps
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($code -ne 0) { throw "trace run failed ($code)" }
} finally { Pop-Location }

$traces = Get-ChildItem $out -Filter *.trace
if (-not $Check) {
    "reference runs: $($traces.Count) levels written to tests\golden"
    exit 0
}
$diff = 0
foreach ($t in $traces) {
    $ref = Join-Path $golden $t.Name
    if (-not (Test-Path $ref)) { "NEW      $($t.Name)"; $diff++; continue }
    if ((Get-FileHash $ref).Hash -ne (Get-FileHash $t.FullName).Hash) { "CHANGED  $($t.Name)"; $diff++ }
}
"reference runs: $($traces.Count) levels, $diff differ from tests\golden"
exit [int]($diff -ne 0)
