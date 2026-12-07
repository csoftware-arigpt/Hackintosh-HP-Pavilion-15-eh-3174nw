# CPU power management (boost, battery and lid caps)

`AMDRyzenCPUPowerManagement` + `SMCAMDProcessor` (both in `Kexts/`, enabled in
`Kernel/Add` after `SMCBatteryManager`) give macOS real P-state control and
frequency sensors. Without them the CPU stays near the base clock and
`hw.cpufrequency` is a static 2.0 GHz.

Hardware P-state table on this Ryzen 7 7730U:

| P-state | Clock |
|---|---|
| P0 | 2000 MHz |
| P1, P2 | 1600 MHz |

**1600 MHz is the floor** — there is no 800 MHz state in the table, so any
"drop to ~800" request is not achievable through this kext.

## amdcpu (diagnostics)

`tools/amdcpu/amdcpu.c` talks to the kext user client (root required):

```sh
clang -framework IOKit tools/amdcpu/amdcpu.c -o amdcpu
sudo ./amdcpu freq        # per-core MHz + current P-state
sudo ./amdcpu pstates     # P0..P2
sudo ./amdcpu pstate 1    # pin 1600 MHz
sudo ./amdcpu cpb 0       # disable Core Performance Boost
```

## ampowerd (automatic policy)

`tools/ampowerd/` is a small root daemon that keeps the CPU sensible:

| State | Action |
|---|---|
| On AC, lid open | `CPB on`, `P0` → boost up to 4.4 GHz |
| On battery | `CPB off`, pinned `P1` (1600 MHz), re-asserted every 5 s |
| Lid closed | `CPB off`, pinned `P1` (1600 MHz) |

Install:

```sh
sudo tools/ampowerd/install.sh
```

Policy file `/usr/local/etc/ampower.conf`:

```
AC_CPB=1   # boost on AC (default)
AC_CPB=0   # steady ~2 GHz on AC, no boost
```

The daemon logs to `/var/log/ampowerd.log` (`lid closed`, `battery:`, `AC:`,
and a 30-second `battery probe: max ... MHz`).

## Notes

* On AC the frequency graph swings 2.4–4.4 GHz — that is normal CPPC/boost
  behavior with macOS's scheduler, not throttling. Set `AC_CPB=0` for flat
  clocks.
* The fan is not controlled or readable by macOS on this HP EC (`SMC Fans`
  reports an unsupported chip), so long sustained boost runs hot (~100 °C).
