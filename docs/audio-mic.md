# Microphone — AMD ACP digital mic

The internal microphone of this laptop is **not** connected to the Realtek
ALC287 HDA codec: it is a digital PDM array behind AMD's Audio Co-Processor
(`1022:15e2`, class `0x048000`). AppleALC (layout 13) drives the speakers and
the 3.5 mm jack, but it cannot see the ACP microphone. macOS has no ACP driver,
so the mic stays silent until a dedicated kext is installed.

Working setup: **[AMDMicrophone Continuity](https://github.com/hrx114514x/AMDMicrophone-Continuity)**
(Generic profile) — the upstream `qhuyduong/AMDMicrophone` works but drops DMA
loops (words cut out) and is quiet; the Continuity fork fixes the ring-buffer
wrap handling.

## Install

The kext depends on `IOAudioFamily`, which loads late in boot, so it **cannot**
be injected from `EFI/OC/Kexts`. It must live in `/Library/Extensions`.

```sh
# 1. copy the prepared bundle (in this repo)
sudo cp -R LibraryExtensions/AMDMicrophoneContinuity.kext /Library/Extensions/
sudo chown -R root:wheel /Library/Extensions/AMDMicrophoneContinuity.kext
sudo chmod -R 755 /Library/Extensions/AMDMicrophoneContinuity.kext
sudo touch /Library/Extensions

# 2. allow untrusted kexts (SIP custom configuration)
#    this repo's config already has csr-active-config = 0x0A0B
sudo csrutil status          # expect "Kext Signing: disabled"

# 3. reboot, then approve the kext:
#    System Settings → Privacy & Security → Security → "Allow"
```

After reboot the input device appears as **AMD Digital Microphone**
(Manufacturer: AMD, Transport: PCI, 48 kHz). Select it as the default input
(Settings → Sound → Input).

> Input volume mapping (fork): 50 = unity, 100 = 2× software gain. If voices
> clip, use 65–75.

## Rebuild from source (no full Xcode needed)

The upstream project is built with `xcodebuild`; this repo's bundle was built
with the Command Line Tools only:

```sh
git clone https://github.com/hrx114514x/AMDMicrophone-Continuity.git
cd AMDMicrophone-Continuity && git submodule update --init --recursive

CFLAGS="-mkernel -fno-builtin -fno-common -fno-exceptions -fno-rtti -nostdlib \
  -stdlib=libc++ -I MacKernelSDK/Headers -DKERNEL -DKERNEL_PRIVATE \
  -DDRIVER_PRIVATE -DAPPLE -DNeXT -DAMDMIC_PROFILE=0 -arch x86_64 -O2 -std=c++17"

mkdir build
clang $CFLAGS -c AMDMicrophone/AMDMicrophoneDevice.cpp -o build/Device.o
clang $CFLAGS -c AMDMicrophone/AMDMicrophoneEngine.cpp -o build/Engine.o
```

A kext must export `_kmod_info`; Xcode gets it from `libkmod.a`, which only
*references* the symbol. Provide it explicitly:

```c
/* build/kmod_info.c */
#include <mach/kmod.h>
static kern_return_t kstart(kmod_info_t *ki, void *d) { return KERN_SUCCESS; }
static kern_return_t kstop(kmod_info_t *ki, void *d) { return KERN_SUCCESS; }
kmod_info_t kmod_info = {
    .info_version = KMOD_INFO_VERSION, .id = -1U,
    .name = "com.hrx.AMDMicrophoneContinuity", .version = "1.0.0",
    .reference_count = -1, .start = kstart, .stop = kstop,
};
```

```sh
clang -mkernel -nostdlib -I MacKernelSDK/Headers -DKERNEL -arch x86_64 \
      -O2 -c build/kmod_info.c -o build/kmod_info.o

ld -r -arch x86_64 -kext -o build/AMDMicrophoneContinuity \
   build/Device.o build/Engine.o build/kmod_info.o
```

Then assemble the bundle (`Contents/Info.plist` + `Contents/MacOS/...`, see the
bundle in this repo), ad-hoc sign it and copy to `/Library/Extensions`.

## Verify

```sh
kmutil showloaded | grep -i AMDMicrophone       # com.hrx.AMDMicrophoneContinuity
ioreg -l -w0 | grep -i -E "DMAMissedLoop|AMDMicrophoneEngine"
```

`DMAMissedLoopCount` should stay at `0`.

## Rollback

If the kext misbehaves, remove it and reboot:

```sh
sudo mv /Library/Extensions/AMDMicrophoneContinuity.kext ~/kext-backup/
sudo touch /Library/Extensions
```
