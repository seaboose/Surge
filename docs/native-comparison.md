# Ghidra showed a third routine that Surge never sampled

Surge matched Ghidra on 15 bytes across two routines in my teaching DLL. Ghidra could read a third routine on disk, but Surge took no runtime samples there. I ran this comparison separately from the desktop app.

## What I measured

Ghidra 12.2 read the exported start and end labels in a packaged `lab_module_v2.dll`. The [read-only script](../checks/ghidra/SurgeLabRanges.java) subtracts the image base to obtain a relative address and hashes the bytes between each pair of labels. It doesn't read Surge's list of approved measurements.

I used [Surge's own collector](../checks/ghidra/observe_lab.py) to take five consecutive samples from the included lab. The [comparison](../checks/ghidra/compare_lab.py) checks file identity before matching complete, approved observations by name. For each sample it compares the relative address, length and SHA-256. A repeated sample cannot fill a missing slot.

| Exported range | Relative address (decimal) | Bytes | Runtime matches in the saved run |
| --- | ---: | ---: | --- |
| LabCodeProbe | 4112 | 9 | 5 of 5 |
| LabCodeSecondary | 8217 | 6 | 5 of 5 |
| LabCodeTertiary | 12319 | 9 | No observations |

Measuring the same 15 bytes five times accounts for the ten agreements. The [assembly](../native/lab_code_v2.asm) defines an extra nine-byte range, but I left its runtime result unknown because the sample omitted it.

Both tools use the same fixture and labels. Agreement at these sample times leaves the rest of the file and the intervals between samples unchecked. I didn’t test decompilation or estimate detection accuracy.

## Replay the saved comparison

From the source root, use Python 3.11 or newer. No DLL or Ghidra installation is needed for this step.

```powershell
python checks/ghidra/compare_lab.py checks/ghidra/teaching-ranges.txt checks/ghidra/teaching-samples.json
```

Compare the [static rows](../checks/ghidra/teaching-ranges.txt) with the [observations](../checks/ghidra/teaching-samples.json). The saved DLL hash begins with `5ef3d12796c7`. A new link can change that hash. Always collect both sides again for a new build.

## Evidence available for each comparison

| Source | DLL hash prefix | Available evidence |
| --- | --- | --- |
| Public exercise | `5ef3d12796c7` | Static rows and observations linked above |
| Local 0.4.6 candidate at `d91b2b5` | `4f813a65ec62` | `Surge-0.4.6-comparison.json` is local to that build. Neither this checkout nor the 0.4.5 download contains it. |

## Repeat it on the packaged teaching build

Use PowerShell 7 from the source root. Set `$app` to the trusted extracted directory containing Surge.exe and `$ghidra` to a configured Ghidra 12.2 installation with its JDK available. Only the runtime step starts the included lab. No game or third-party sample is involved.

```powershell
$work = (New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))).FullName
$dll = Join-Path $app 'resources/app/native/build/lab_module_v2.dll'
Get-FileHash -Algorithm SHA256 $dll
& "$ghidra/support/analyzeHeadless.bat" $work SurgeLab -import $dll -noanalysis -scriptPath "$PWD/checks/ghidra" -postScript SurgeLabRanges.java -readOnly *> "$work/static.log"
if ($LASTEXITCODE) { throw 'Static read failed' }
& "$app/resources/python/python.exe" -I -B checks/ghidra/observe_lab.py > "$work/runtime.json"
if ($LASTEXITCODE) { throw 'Collection failed' }
python checks/ghidra/compare_lab.py "$work/static.log" "$work/runtime.json"
```

Match the printed module hash to the file hash. Keep the log private because it can contain local paths. The public teaching rows contain only measurements. [Review worksheet](review-guide.md)
