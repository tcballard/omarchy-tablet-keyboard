"""Time the production wire adapters and the optimised C++ backend on Linux."""
import os
from pathlib import Path
import statistics as stats
import subprocess as sp

root = Path(__file__).resolve().parents[1]
samples = {key: [] for key in ("cpp", "fast-" + os.uname().machine, os.uname().machine)}
checksums = set()
for i in range(12):
    keys = list(samples)
    keys = keys[i % 3:] + keys[:i % 3]
    if i % 2:
        keys.reverse()
    for key in keys:
        exe = root / "out" / key / "wire-test"
        ns, rss, checksum = sp.check_output([exe, "--bench"], text=True).split()
        checksums.add(checksum)
        samples[key].append((float(ns), int(rss)))
if len(checksums) != 1:
    raise RuntimeError("Different event streams")
print("12 runs x 500,000 events per variant. CPU", os.uname().machine)
for name, runs in zip(("Qt C++", "charconv C++", "Blood"), samples.values()):
    ns, rss = zip(*runs)
    print(f"{name:13} median {stats.median(ns):.1f} ns/event "
          f"(range {min(ns):.1f}–{max(ns):.1f}), median process max RSS {stats.median(rss):g} KiB")
