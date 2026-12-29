[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet(1,3,5,10)][int]$Students,
    [Parameter(Mandatory)][int]$TeacherPid,
    [Parameter(Mandatory)][string]$Adapter,
    [ValidateRange(2,86400)][int]$Seconds = 300,
    [Parameter(Mandatory)][string]$OutputFile
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $OutputFile) { throw 'Use a new output filename.' }
$teacher = Get-Process -Id $TeacherPid
if ($teacher.ProcessName -ne 'KarizmiTeacher') { throw 'Select the running Teacher PID.' }
$device = @(Get-NetAdapter -Name $Adapter | Where-Object { $_.Name -eq $Adapter })
if ($device.Count -ne 1) { throw 'Specify exactly one network adapter.' }
$timer = [Diagnostics.Stopwatch]::StartNew()
$cpu = $teacher.TotalProcessorTime.TotalSeconds
$stats = Get-NetAdapterStatistics -Name $Adapter
$then = $timer.Elapsed.TotalSeconds
$rows = while ($timer.Elapsed.TotalSeconds -lt $Seconds) {
    Start-Sleep -Milliseconds 1000
    $teacher.Refresh()
    if ($teacher.HasExited) { Write-Warning 'Teacher exited during measurement.'; break }
    $current = Get-NetAdapterStatistics -Name $Adapter
    $time = $timer.Elapsed.TotalSeconds
    $delta = $time - $then
    $next = $teacher.TotalProcessorTime.TotalSeconds
    $rx = if ($current.ReceivedBytes -ge $stats.ReceivedBytes) { [math]::Round(8 * ($current.ReceivedBytes - $stats.ReceivedBytes) / $delta / 1e6,3) }
    $tx = if ($current.SentBytes -ge $stats.SentBytes) { [math]::Round(8 * ($current.SentBytes - $stats.SentBytes) / $delta / 1e6,3) }
    [pscustomobject]@{
        students = $Students
        elapsed_s = [math]::Round($time,3)
        cpu_machine_pct = [math]::Round(100 * ($next - $cpu) / $delta / [Environment]::ProcessorCount,2)
        working_mib = [math]::Round($teacher.WorkingSet64 / 1MB,2)
        private_mib = [math]::Round($teacher.PrivateMemorySize64 / 1MB,2)
        handles = $teacher.HandleCount
        threads = $teacher.Threads.Count
        adapter_rx_mbps = $rx
        adapter_tx_mbps = $tx
    }
    $then = $time
    $cpu = $next
    $stats = $current
}
$rows | Export-Csv -LiteralPath $OutputFile -NoTypeInformation -NoClobber
