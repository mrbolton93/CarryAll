[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Before,
    [Parameter(Mandatory)][string]$After,
    [ValidateRange(1,1000)][int]$DisplayLimit = 30
)
$ErrorActionPreference = 'Stop'

function Read-Scan([string]$Path) {
    $file = Get-Item -LiteralPath $Path
    if ($file.Name -notmatch '^snapshot-.*\.csv$' -or
        $file.Name -match '\.(partial|bags)\.csv$') {
        throw "Select a full snapshot CSV, not the .bags.csv or .partial.csv: $Path"
    }
    $rows = @(Import-Csv -LiteralPath $file.FullName)
    if ($rows.Count -eq 0) { throw "Empty snapshot: $Path" }
    $report = [IO.Path]::ChangeExtension($file.FullName,'.bags.csv')
    if (-not (Test-Path -LiteralPath $report)) { throw "Missing matching bag report: $report" }
    $bagRows = @(Import-Csv -LiteralPath $report)
    $meta = [IO.Path]::ChangeExtension($file.FullName,'.summary.txt')
    $complete = (Test-Path -LiteralPath $meta) -and
        (@(Get-Content -LiteralPath $meta) -contains 'status=complete')
    $index = @{}
    foreach ($r in $rows) { $index[$r.guid] = $r }
    [pscustomobject]@{ File=$file; Rows=$rows; Bags=$bagRows; Index=$index; Complete=$complete }
}
$a = Read-Scan $Before
$b = Read-Scan $After
if (-not $a.Complete -or -not $b.Complete) { Write-Warning 'Incomplete coverage: absence is not proof of removal.' }
if ($a.Rows[0].inventory -ne $b.Rows[0].inventory -or $a.Rows[0].guid -ne $b.Rows[0].guid) {
    Write-Warning 'Different controlled inventory or root; compare only with care.'
}
Write-Host "Before: $($a.File.Name) ($($a.Bags.Count) research records)"
Write-Host "After:  $($b.File.Name) ($($b.Bags.Count) research records)"

# Group by structural path, not transient GUID. Counts are observations, not
# proof of bag type, owner, contents, or physical attachment.
function Count-Paths($Scan) {
    $counts = @{}
    foreach ($r in $Scan.Bags) {
        $key = "$($r.branch_hint)|$($r.ancestry)"
        if (-not $counts.ContainsKey($key)) { $counts[$key]=0 }
        $counts[$key]++
    }
    return $counts
}
$old = Count-Paths $a
$new = Count-Paths $b
$changes = @(
    foreach ($key in @(@($old.Keys)+@($new.Keys) | Sort-Object -Unique)) {
        $x=[int]$old[$key]; $y=[int]$new[$key]
        if ($x -ne $y) {
            [pscustomobject]@{ before=$x; after=$y; path=$key }
        }
    }
)
Write-Host "`nStructural path count changes: $($changes.Count)"
$changes | Select-Object -First $DisplayLimit | Format-Table -Wrap -AutoSize

# Also inspect byte changes on surviving bag-related GUIDs AND their ancestors.
# No assumptions about undocumented offsets (including equipped at 0x28).
$ids = @{}
foreach ($scan in @($a,$b)) {
    foreach ($r in $scan.Bags) {
        $cur=$r.guid
        $visited=@{}
        while ($cur -and $scan.Index.ContainsKey($cur) -and -not $visited.ContainsKey($cur)) {
            $visited[$cur]=$true
            $ids[$cur]=$true
            $cur=$scan.Index[$cur].traversal_parent
        }
    }
}
$raw = @(
    foreach ($id in $ids.Keys) {
        if (-not $a.Index.ContainsKey($id) -or -not $b.Index.ContainsKey($id)) { continue }
        $x=$a.Index[$id]; $y=$b.Index[$id]
        if ($x.raw_hex -eq $y.raw_hex -or $x.raw_hex.Length -ne $y.raw_hex.Length) { continue }
        $offsets = @(
            for ($i=0; $i -lt $x.raw_hex.Length; $i+=2) {
                $left=$x.raw_hex.Substring($i,2); $right=$y.raw_hex.Substring($i,2)
                if ($left -ne $right) { '0x{0:X2}:{1}>{2}' -f ($i/2 -as [int]),$left,$right }
            }
        )
        [pscustomobject]@{ hash=$x.hash; slot=$x.slot; guid=$id; offsets=($offsets -join ' ') }
    }
)
Write-Host "`nSurviving bag-related GUIDs with raw-byte changes: $($raw.Count)"
$raw | Sort-Object hash,guid | Select-Object -First $DisplayLimit | Format-Table -Wrap -AutoSize

$prefix = Join-Path $b.File.DirectoryName ("bag-comparison-" + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
if ($changes.Count) { $changes | Export-Csv -LiteralPath "$prefix-paths.csv" -Encoding UTF8 }
if ($raw.Count) { $raw | Export-Csv -LiteralPath "$prefix-bytes.csv" -Encoding UTF8 }
Write-Host "Full nonempty comparisons saved beside the snapshots (prefix: $prefix)"
