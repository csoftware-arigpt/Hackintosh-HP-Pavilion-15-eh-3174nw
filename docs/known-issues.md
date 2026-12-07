# Known issues

Current state of this hackintosh build. Updated Nov 2026.

## 1. Sleep / wake — ❌ broken

Sleep does not work: the machine does not go to sleep / wake up reliably.

This is the hardest area on **AMD Ryzen (Renoir/Barcelo) hackintoshes** — Apple's S3 suspend path is heavily macOS-SMBIOS dependent, and Renoir platform support is incomplete in the open-source stack.

Things that usually help to try (not yet confirmed working here):

- `pmset -g` — check which assertion generators block sleep: `pmset assertions`
- Disable in Settings → Energy: "Wake for network access", "Power Nap"
- Remove USB devices that hold wakeassertions
- Check `log show --predicate 'sender == "powerd"' --last 10m` for wake reason
- Inspect `_PRW` objects of USB/XHC/GLAN in DSDT; add corrected values in a new SSDT
- Try `sudo pmset -a hibernatemode 0` (avoid deep standby)

## 2. CPU: Turbo Boost — ✅ resolved

Boost works with `AMDRyzenCPUPowerManagement` + `SMCAMDProcessor` loaded
(enabled in `Kernel/Add` after `SMCBatteryManager`). Frequencies swing
1.6–4.4 GHz; `docs/power-management.md` describes the optional `ampowerd`
daemon that caps the CPU at 1600 MHz on battery / closed lid.

## 3. Graphics — ⚠️ partial

Metal 3 reported OK, but general behavior is glitchy.

Known/typical NootedRed limitations on Renoir/Barcelo:

- Boot-arg `-NRedDPDelay` is already used here for DP/external display handshake
- Some monitors/DP timings may need additional NootedRed boot-args (see NootedRed README)
- Cosmetic: 512 MB VRAM is reported instead of real carve-out
- Occasional issues with hardware video decode rates are common

## 4. Bluetooth — ✅ resolved

RTL8852BE Bluetooth works via `RealtekBluetoothFirmware.kext` +
`BlueToolFixup.kext` with boot-args `-btlfxboardid -btlfxallowanyaddr`
(pairing, audio, RFCOMM/SPP all functional).

## 5. Wi-Fi — works, legacy stack

Wi-Fi works only because this build injects the old `IO80211FamilyLegacy` +
`IOSkywalkFamily` (SIP is partially relaxed via `csr-active-config = 0x0B0B`).
Keep these three in perfect sync: `AirPort_RTW89` + `IO80211FamilyLegacy` + `IOSkywalkFamily`.
