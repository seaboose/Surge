# What did Ghidra tell me that Surge couldn't?

I used a DLL from my own teaching project to learn how much evidence a runtime observation can support. This exercise is optional. It runs separately from the desktop app.

## What I measured

Ghidra 12.2 read the exported start and end labels in a packaged `lab_module_v2.dll`. The [read-only script](../checks/ghidra/SurgeLabRanges.java) subtracts the image base to obtain a relative address and hashes the bytes between each pair of labels. It doesn't read Surge's list of approved measurements.

I used [Surge's own collector](../checks/ghidra/observe_lab.py) to take five consecutive samples from the included lab. The [comparison](../checks/ghidra/compare_lab.py) checks the file identity before matching complete, approved observations by name. It checks relative address, length and SHA-256 for each sample. A repeated sample cannot fill a missing slot.

| Exported range | Relative address (decimal) | Bytes | Runtime matches in the saved run |
| --- | ---: | ---: | --- |
| LabCodeProbe | 4112 | 9 | 5 of 5 |
| LabCodeSecondary | 8217 | 6 | 5 of 5 |
| LabCodeTertiary | 12319 | 9 | No observations |

All ten comparisons agreed. That's **15 distinct bytes measured repeatedly**. The [assembly](../native/lab_code_v2.asm) defines another nine-byte range. Ghidra could read it on disk. Surge's normal sample left it out. Reporting that row as clean would turn missing evidence into a finding.

These tools share a fixture and its labels. They obtain bytes from different places. The experiment checks agreement on those bytes at the sample times. It can't establish the integrity of the rest of the file or what happened between samples. It doesn't test decompilation or measure detection accuracy.

## Replay the saved comparison

From the source root, use Python 3.11 or newer. No DLL or Ghidra installation is needed for this step.

```powershell
python checks/ghidra/compare_lab.py checks/ghidra/teaching-ranges.txt checks/ghidra/teaching-samples.json
```

Compare the [static rows](../checks/ghidra/teaching-ranges.txt) with the [observations](../checks/ghidra/teaching-samples.json). The saved DLL hash begins with `5ef3d12796c7`. A new link can change that hash. Always collect both sides again for a new build.

## Which comparison can I reproduce?

The public replay uses the two files linked above. I also tested a local 0.4.6 candidate built from `d91b2b5`. Its DLL hash began with `4f813a65ec62`. The separate `Surge-0.4.6-comparison.json` belongs to that unpublished candidate. It is unavailable in this checkout and the 0.4.5 download. Keep those measurements separate from the public replay.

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
