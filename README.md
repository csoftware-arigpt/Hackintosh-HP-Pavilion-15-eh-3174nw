# HP Pavilion 15-eh3174nw Hackintosh (OpenCore EFI)

Working EFI folder for running macOS on **HP Pavilion 15-eh3174nw** (AMD Ryzen 7 7730U / Barcelo-R, Radeon Vega iGPU).

> ⚠️ **Read before first boot:** `config.plist` ships **without serial numbers on purpose**.
> Generate your own SMBIOS first — see [`docs/serial-generation-guide.md`](docs/serial-generation-guide.md).

![macOS](https://img.shields.io/badge/macOS-Sequoia%2015.8.2-black)
![OpenCore](https://img.shields.io/badge/OpenCore-1.0.5--style%20config-blue)
![SMBIOS](https://img.shields.io/badge/SMBIOS-MacBookPro16%2C2-orange)

![About This Mac](docs/about-this-mac.png)

> **macOS Sequoia 15.8.2 running on an actual HP Pavilion 15-eh3174nw.**

## Hardware

| Component | Detail |
|---|---|
| Laptop | HP Pavilion 15-eh3174nw |
| CPU | AMD Ryzen 7 7730U (8C/16T, Zen 3, base 2.0 GHz / boost 4.5 GHz) |
| iGPU | AMD Radeon Vega 7 (Barcelo `0x15e7`) — via **NootedRed** |
| Display | 15.6" 1920×1080 @60 Hz |
| RAM | 32 GB DDR4-3200 (2 × 16 GB) |
| Wi-Fi | Realtek RTL8852BE (802.11ac) — via **AirPort_RTW89** |
| Bluetooth | Realtek RTL8852BE (BT part) — via **RealtekBluetoothFirmware** + **BlueToolFixup** |
| Audio | Realtek ALC287 — via **AppleALC**, layout `alcid=13` |
| Microphone | ACP digital PDM array (`1022:15e2`) — via **AMDMicrophone Continuity** |
| Webcam | HP Wide Vision HD (UVC, up to 720p30, no built-in mic) |
| SSD | SAMSUNG MZVL41T0HBLB-00BH1 — 1 TB NVMe, TRIM: yes (via **NVMeFix**) |
| SMBIOS | `MacBookPro16,2` |

## Status: works / partial / broken

| Feature | Status | Notes |
|---|---|---|
| Boot / kernel | ✅ Works | Boots and runs fine |
| Wi-Fi (RTL8852BE) | ✅ Works | 2.4/5 GHz, 802.11ac, AirDrop shows as supported |
| Audio | ✅ Works | AppleALC, layout `21` (`alcid=21`) |
| Keyboard | ✅ Works | VoodooPS2Controller |
| Touchpad | ✅ Works | VoodooI2C + VoodooI2CHID |
| USB | ✅ Works | USBToolBox map (`UTBMap.kext`) |
| NVMe | ✅ Works | NVMeFix |
| Battery status | ✅ Works | ECEnabler + SMCBatteryManager |
| Microphone | ✅ Works | AMDMicrophone Continuity (ACP), see [`docs/audio-mic.md`](docs/audio-mic.md) |
| Webcam | ✅ Works | UVC; Photo Booth crashes (OpenGL) — use QuickTime/FaceTime/browser |
| Brightness | ❌ **Not controllable** | No hardware backlight path through NootedRed; `IODisplay` returns unsupported |
| Ambient light sensor | ✅ Works | Stub SSDT-ALS0 + SMCLightSensor |
| **CPU — Turbo Boost** | ✅ Works | AMDRyzenCPUPowerManagement + SMCAMDProcessor; 1.6–4.4 GHz, see [`docs/power-management.md`](docs/power-management.md) |
| **Graphics** | ⚠️ **Partial** | Metal 3 works, but with glitches — see [known issues](docs/known-issues.md) |
| **Sleep / wake** | ❌ **Broken** | Sleep does not work — see [known issues](docs/known-issues.md) |
| Bluetooth | ✅ Works | RTL8852BE (BT) via RealtekBluetoothFirmware + BlueToolFixup, boot-args `-btlfxboardid -btlfxallowanyaddr` |

Note: `About This Mac` shows the real CPU name **AMD Ryzen 7 7730U** (RestrictEvents `revpatch=cpuname` + `revcpuname` NVRAM). The **Processor Speed 2 GHz** line is still SMBIOS cosmetic — the real clocks are 1.6–4.4 GHz (see [`docs/power-management.md`](docs/power-management.md)). The `MacBookPro16,2` identifier itself is the SMBIOS spoof and is expected on an AMD hackintosh.

## Boot-args used

```
keepsyms=1 debug=0x100 watchdog=0 -NRedDPDelay alcid=13 alcverbs=1 \
  -btlfxboardid -btlfxallowanyaddr -vi2c-force-polling \
  revpatch=cpuname revcpu=1
```

* `-NRedDPDelay` — NootedRed: delays DP handshake (external display quirk)
* `alcid=13 alcverbs=1` — AppleALC layout for ALC287 (speakers + jack); the ACP
  microphone is handled separately by AMDMicrophone Continuity
* `-btlfxboardid -btlfxallowanyaddr` — Realtek BT firmware fix-ups (RTL8852BE)
* `-vi2c-force-polling` — VoodooI2C polling workaround for the touchpad
* `revpatch=cpuname revcpu=1` — RestrictEvents: real CPU name in System Information
* SIP is set to partial (`csr-active-config = 0x0A0B`) to allow NootedRed / legacy
  Wi-Fi / the unsigned AMDMicrophone kext

## ACPI

| File | Purpose |
|---|---|
| `SSDT-EC-USBX.aml` | Fake EC device + USBX power properties |
| `SSDT-PNLF.aml` | Panel backlight device for NootedRed |
| `SSDT-ALS0.aml` | Ambient light sensor stub |
| `SSDT-PLUG-ALT.aml` | CPU plugin / HP (`8BC7`) MADT compatibility, CPU IDs 1–16 |

## Kexts

| Kext | Version | Purpose |
|---|---|---|
| Lilu | 1.7.2 | Patcher base (required) |
| RestrictEvents | 1.1.6 | Real CPU name in System Information (`revpatch=cpuname`) |
| VirtualSMC | 1.3.8 | SMC emulation |
| NootedRed | 0.8.10 | AMD Renoir/Barcelo iGPU driver |
| AMDRyzenCPUPowerManagement | 0.7.2 | AMD P-states / Turbo Boost |
| SMCAMDProcessor | 1 | CPU frequency/power sensors (plugin) |
| AppleALC | 1.9.8 | Audio |
| AirPort_RTW89 | 0.5.0 + IO80211FamilyLegacy + IOSkywalkFamily | Realtek Wi-Fi |
| BlueToolFixup | 2.7.2 | Bluetooth (currently not working) |
| RealtekBluetoothFirmware | 1.0.2 | BT firmware loader (currently not working) |
| AMFIPass | 1.4.1 | Kext signature enforcement relaxation |
| AppleMCEReporterDisabler | 1.2 | Prevents AppleMCEReporter panic on AMD |
| BrightnessKeys | 1.0.3 | Brightness hotkeys |
| ECEnabler | 1.0.6 | Full-size EC access (battery) |
| ForgedInvariant | 1.5.0 | AMD CPU invariant TSC workaround |
| NVMeFix | 1.1.3 | NVMe power/kernel fixes |
| SMCBatteryManager | 1.3.8 | Battery stats |
| SMCLightSensor | 1.3.8 | ALS |
| USBToolBox / UTBMap | 1.2.0 / 1.1 | USB port map |
| VoodooI2C / VoodooI2CHID | 2.9.1 | I2C touchpad |
| VoodooPS2Controller | 2.3.7 | PS2 emulation (keyboard) |

## Docs

* [`docs/serial-generation-guide.md`](docs/serial-generation-guide.md) — how to generate your own Serial / MLB / ROM / UUID and fill `config.plist`
* [`docs/known-issues.md`](docs/known-issues.md) — what is broken, why, and possible fixes
* [`docs/audio-mic.md`](docs/audio-mic.md) — ACP microphone via AMDMicrophone Continuity (install, build without Xcode, rollback)
* [`docs/power-management.md`](docs/power-management.md) — Turbo Boost, battery/lid caps, `amdcpu` and `ampowerd`

## Extra pieces in this repo

| Path | What |
|---|---|
| `LibraryExtensions/AMDMicrophoneContinuity.kext` | ACP microphone kext (Generic profile) — install to `/Library/Extensions`, not OC |
| `tools/amdcpu/` | CLI to read clocks and pin P-states / toggle CPB |
| `tools/ampowerd/` | root daemon: boost on AC, 1600 MHz cap on battery and with the lid closed |

Known limits:

* **Brightness** cannot be controlled: the panel exposes no usable backlight
  path through NootedRed (`IODisplay` returns `kIOReturnUnsupported`, MCCS
  `vblm` writes have no physical effect).
* **Photo Booth** crashes in `AMDRadeonX5000GLDriver` (OpenGL) — NootedRed
  limitation; QuickTime, FaceTime, Discord and browsers use AVFoundation/Metal
  and work with the webcam.

## Installation

1. Mount your EFI partition.
2. Replace its contents with this folder (`ACPI`, `Drivers`, `Kexts`, `Resources`, `Tools`, `OpenCore.efi`, `config.plist`).
3. **Generate and apply your own serials** (see the guide above) — do not skip this.
4. Reset NVRAM on the next boot.
5. Update OpenCore + kexts — always update all of them together.

## Credits

* [OpenCore](https://github.com/acidanthera/OpenCorePkg) — Acidanthera
* [Lilu](https://github.com/acidanthera/Lilu) & friends — Acidanthera & community
* [NootedRed](https://github.com/ChefKissArchives/NootedRed) — ChefKiss Archives (AMD iGPU support)
* `AirPort_RTW89` — see `Kexts/AirPort_RTW89.kext/Contents/Resources/CREDITS.md`
* [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C) — Ben Miner et al.
* [USBToolBox](https://github.com/USBToolBox/kext) — USBToolBox
* [Dortania guides](https://dortania.github.io/) — documentation where most of this is learned from
