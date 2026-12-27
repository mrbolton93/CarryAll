[CmdletBinding()]
param(
    [string]$Before,
    [string]$After,
    [string]$CandidateHash = "0F8B3AA4",
    [int]$DisplayLimit = 25,
    [string]$Folder = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if (-not $Folder) { $Folder = Join-Path $root "snapshots" }
$folder = $Folder
$CandidateHash = $CandidateHash.ToUpperInvariant() -replace '^0X', ''

if ($CandidateHash -notmatch '^[0-9A-F]{8}$') {
    throw "CandidateHash must be an eight-digit hexadecimal item hash."
}
if ($DisplayLimit -lt 1) { throw "DisplayLimit must be positive." }

function Resolve-Snapshot([string]$Path) {
    if (-not [IO.Path]::IsPathRooted($Path)) {
        $Path = Join-Path $folder $Path
    }
    $item = Get-Item -LiteralPath $Path
    if ($item.Name -notmatch '^snapshot-.*\.csv$' -or
        $item.Name -match '\.(partial|bags)\.csv$') {
        throw "Expected a finished snapshot CSV: $Path"
    }
    return $item
}

function Read-Meta($File) {
    $path = [IO.Path]::ChangeExtension($File.FullName, '.summary.txt')
    $meta = @{}
    if (Test-Path -LiteralPath $path) {
        foreach ($line in Get-Content -LiteralPath $path) {
            $parts = $line -split '=',2
            if ($parts.Count -eq 2) { $meta[$parts[0]] = $parts[1] }
        }
    }
    return $meta
}

function Read-Rows($File) {
    $rows = @(Import-Csv -LiteralPath $File.FullName)
    if ($rows.Count -eq 0 -or -not $rows[0].PSObject.Properties['traversal_parent']) {
        throw "Invalid or empty CarryAll snapshot: $($File.Name)"
    }
    return $rows
}

function Show-Snapshot($File, $Rows, $Meta) {
    $status = if ($Meta.ContainsKey('status')) { $Meta['status'] } else { 'unknown' }
    Write-Host "$($File.Name): $($Rows.Count) records; status=$status; inventory=$($Rows[0].inventory); root=$($Rows[0].hash)"
    if ($status -ne 'complete') {
        Write-Warning "Coverage is limited or unknown. A missing GUID does not establish removal."
    }
    if ($Meta.ContainsKey('root_stop')) {
        Write-Host "  root_stop=$($Meta['root_stop']); failed_child_reads=$($Meta['failed_child_reads'])"
    }
}

function Show-Candidate($Rows, [string]$Label) {
    $matches = @($Rows | Where-Object { $_.hash -eq $CandidateHash })
    Write-Host "`n$Label candidate $CandidateHash - $($matches.Count) match(es)"
    if ($matches.Count -eq 0) { return }

    # Follow traversal edges rather than assuming the GUID in the record's parent field
    # is identical to the edge through which the scanner actually discovered the record.
    $byParent = @{}
    foreach ($row in $Rows) {
        if ($row.traversal_parent) {
            if (-not $byParent.ContainsKey($row.traversal_parent)) {
                $byParent[$row.traversal_parent] = [System.Collections.Generic.List[object]]::new()
            }
            $byParent[$row.traversal_parent].Add($row)
        }
    }
    $seen = [System.Collections.Generic.HashSet[string]]::new(
        [StringComparer]::OrdinalIgnoreCase)
    $queue = [System.Collections.Generic.Queue[object]]::new()
    foreach ($match in $matches) { $queue.Enqueue($match) }
    $tree = [System.Collections.Generic.List[object]]::new()
    while ($queue.Count -gt 0) {
        $row = $queue.Dequeue()
        if (-not $seen.Add($row.guid)) { continue }
        $tree.Add($row)
        if ($byParent.ContainsKey($row.guid)) {
            foreach ($child in $byParent[$row.guid]) { $queue.Enqueue($child) }
        }
    }
    $tree | Select-Object -First $DisplayLimit depth,hash,slot,equipped,children,guid,traversal_parent |
        Format-Table -AutoSize | Out-Host
    if ($tree.Count -gt $DisplayLimit) {
        Write-Host "Displayed $DisplayLimit of $($tree.Count) candidate-subtree records; full records are in the snapshot."
    }
}

if (-not $Before -and -not $After) {
    $files = @(Get-ChildItem -LiteralPath $folder -File -Filter 'snapshot-*.csv' |
        Where-Object { $_.Name -notmatch '\.(partial|bags)\.csv$' } |
        Sort-Object LastWriteTimeUtc,Name)
    if ($files.Count -eq 0) { throw "No finished snapshots found in $folder" }
    $After = $files[-1].FullName
    if ($files.Count -ge 2) { $Before = $files[-2].FullName }
}
if (-not $After) { $After = $Before; $Before = "" }

$aFile = Resolve-Snapshot $After
$aRows = @(Read-Rows $aFile)
$aMeta = Read-Meta $aFile
Show-Snapshot $aFile $aRows $aMeta

if (-not $Before) {
    Show-Candidate $aRows "Snapshot"
    return
}

$bFile = Resolve-Snapshot $Before
$bRows = @(Read-Rows $bFile)
$bMeta = Read-Meta $bFile
Show-Snapshot $bFile $bRows $bMeta

if ($bRows[0].inventory -ne $aRows[0].inventory -or
    $bRows[0].guid -ne $aRows[0].guid) {
    Write-Warning "Different inventory or reachable root; these snapshots may not be directly comparable."
}
if ($bFile.FullName -eq $aFile.FullName) {
    throw "Choose two different snapshot files."
}

$old = @{}; $new = @{}
foreach ($r in $bRows) { $old[$r.guid] = $r }
foreach ($r in $aRows) { $new[$r.guid] = $r }

$fields = @('traversal_parent','record_parent','hash','slot','equipped','children')
$changes = @(
    foreach ($key in $old.Keys) {
        $o=$old[$key]
        if (-not $new.ContainsKey($key)) {
            [pscustomobject]@{ change='Not observed after'; guid=$key; hash=$o.hash;
                fields=''; before_parent=$o.traversal_parent; after_parent='';
                before_slot=$o.slot; after_slot=''; before_children=$o.children; after_children='' }
        } else {
            $n=$new[$key]
            $changed=@($fields | Where-Object { $o.$_ -ne $n.$_ })
            if ($changed.Count -gt 0) {
                [pscustomobject]@{ change='Changed'; guid=$key; hash=$n.hash;
                    fields=($changed -join ';'); before_parent=$o.traversal_parent;
                    after_parent=$n.traversal_parent; before_slot=$o.slot;
                    after_slot=$n.slot; before_children=$o.children; after_children=$n.children }
            }
        }
    }
    foreach ($key in $new.Keys) {
        if (-not $old.ContainsKey($key)) {
            $n=$new[$key]
            [pscustomobject]@{ change='Newly observed'; guid=$key; hash=$n.hash;
                fields=''; before_parent=''; after_parent=$n.traversal_parent;
                before_slot=''; after_slot=$n.slot; before_children=''; after_children=$n.children }
        }
    }
)

$changes = @($changes | Sort-Object change,hash,guid)
Write-Host "`nComparison: $($bFile.Name) -> $($aFile.Name)"
Write-Host "Newly observed: $(@($changes | Where-Object change -eq 'Newly observed').Count)"
Write-Host "Not observed after: $(@($changes | Where-Object change -eq 'Not observed after').Count)"
Write-Host "Changed structural fields: $(@($changes | Where-Object change -eq 'Changed').Count)"
Write-Host "Raw-byte-only differences are deliberately excluded from this structural diff."
if ($changes.Count -gt 0) {
    $output = Join-Path $aFile.DirectoryName ("comparison-" + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + ".csv")
    $changes | Export-Csv -LiteralPath $output -Encoding UTF8
    $changes | Select-Object -First $DisplayLimit change,hash,fields,guid |
        Format-Table -AutoSize | Out-Host
    Write-Host "Full structural diff: $output"
}

Show-Candidate $bRows "Before"
Show-Candidate $aRows "After"
