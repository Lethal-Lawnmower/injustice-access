# SPDX-License-Identifier: GPL-3.0-only
# Tries "Remove Other Mod.exe" on real Windows, with administrator rights, in a folder that also holds the mod
# and load_test.exe. Changes the registry entry of Injustice2.exe: only for a throwaway machine.
param([string]$Folder, [string]$NvdaLog)
$ErrorActionPreference = 'Stop'
$key = 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\Injustice2.exe'
$exe = Join-Path $Folder 'InjusticeAccess\Remove Other Mod.exe'
$kept = Join-Path $Folder 'InjusticeAccess\other-mod-kept.txt'
$launcher = '"C:\Games\Injustice2_Launcher.exe"'
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Box {
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string kind, string title);
  [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr window, uint message, IntPtr a, IntPtr b);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetDlgItemTextW(IntPtr window, int id, System.Text.StringBuilder text, int size);
}
'@
function Find { [Box]::FindWindowW('#32770', 'Injustice Access: remove other mod') }
function Answer($text, $button) {
  $end = (Get-Date).AddSeconds(30)
  while ((Find) -eq [IntPtr]::Zero) { if ((Get-Date) -gt $end) { throw "no box: $text" }; Start-Sleep -Milliseconds 200 }
  Start-Sleep 6   # time for NVDA to read it
  $window = Find; $shown = New-Object Text.StringBuilder 2000
  [void][Box]::GetDlgItemTextW($window, 0xFFFF, $shown, 2000)
  Write-Host "box: $shown"
  if ("$shown" -notlike "*$text*") { throw "expected: $text" }
  [void][Box]::PostMessageW($window, 0x111, [IntPtr]$button, [IntPtr]::Zero)
  Start-Sleep 1
}
function Entry { (Get-ItemProperty $key -ErrorAction SilentlyContinue).Debugger }
function Set-Entry($value) { New-Item $key -Force | Out-Null; Set-ItemProperty $key Debugger $value }
function Check($what, $ok) { Write-Host "$(if ($ok) {'ok  '} else {'FAIL'}) $what"; if (-not $ok) { exit 1 } }
$yes = 6; $no = 7; $close = 2   # 2 closes a box that has only OK

$p = Start-Process $exe -PassThru
Answer 'nothing to remove' $close; $p.WaitForExit()
Check 'nothing there' ($p.ExitCode -eq 0)

Set-Entry '"C:\Tools\other-debugger.exe"'
$p = Start-Process $exe -PassThru
Answer 'nothing to remove' $close; $p.WaitForExit()
Check 'somebody else''s entry stays' ((Entry) -eq '"C:\Tools\other-debugger.exe"')

$game = Join-Path $Folder 'Injustice2.exe'
Remove-Item $key -Recurse
Copy-Item (Join-Path $Folder 'load_test.exe') $game
Set-Entry $launcher
$started = try { Start-Process $game -WorkingDirectory $Folder -PassThru | Out-Null; $true } catch { $false }
Check 'the game cannot start when the launcher is gone' (-not $started)

# The mod finds the entry, starts the remover, and the remover waits for the game.
Remove-Item $key -Recurse
$long = Join-Path $Folder 'standin'; New-Item -ItemType Directory $long -Force | Out-Null
Copy-Item "$env:SystemRoot\System32\ping.exe" (Join-Path $long 'Injustice2.exe')
$g = Start-Process (Join-Path $long 'Injustice2.exe') -ArgumentList '-n', '600', '127.0.0.1' -PassThru -WindowStyle Hidden
Set-Entry $launcher
Push-Location $Folder; .\load_test.exe | Out-Host; Pop-Location
Get-Content (Join-Path $Folder 'InjusticeAccess\injustice-access.log') | Out-Host
Check 'the mod started the remover' ([bool](Select-String (Join-Path $Folder 'InjusticeAccess\injustice-access.log') -Pattern 'remover waits'))
Start-Sleep 8
Check 'no question while the game runs' ((Find) -eq [IntPtr]::Zero)
Stop-Process $g.Id
Answer 'Turn the other mod off?' $no
Start-Sleep 2
Check 'No keeps the entry and is remembered' (((Entry) -eq $launcher) -and (Test-Path $kept))

Set-ItemProperty $key MitigationTest 1 -Type DWord
$p = Start-Process $exe -PassThru
Answer 'Turn the other mod off?' $yes
Answer 'Done.' $close; $p.WaitForExit()
Check 'Yes removes only that value' (($p.ExitCode -eq 0) -and -not (Entry) -and (Get-ItemProperty $key).MitigationTest -eq 1)

Remove-Item $key -Recurse; Set-Entry $launcher
$p = Start-Process $exe -PassThru
Answer 'Turn the other mod off?' $yes
Answer 'Done.' $close; $p.WaitForExit()
Check 'an empty key goes too' (-not (Test-Path $key))

foreach ($line in 'nothing to remove', 'Turn the other mod off', 'no longer starts with Injustice 2', 'These mods will conflict with each other. Please remove the other mod') {
  Check "NVDA said: $line" ([bool](Select-String -Path $NvdaLog -Pattern $line -SimpleMatch))
}
