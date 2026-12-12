# Sony Xperia XA Dual (tuba) · LineageOS 16.0

Unofficial Android 9 device configuration for the **F3112** dual-SIM model. Based on [SonyCustoms/device_sony_tuba](https://github.com/SonyCustoms/device_sony_tuba/tree/oreo), with the original commit history preserved.

## Source layout

| Path | Source |
| --- | --- |
| `device/sony/tuba` | This repository, branch `lineage-16.0` |
| `kernel/sony/tuba` | [Kernel for the hotspot-fix build](https://github.com/verityboss99/kernel_sony_tuba/tree/lineage-16.0-20261201-hotspot-fix), configuration `tubads_defconfig` |
| `vendor/sony/tuba` | [Vendor makefiles and OTA extractor](https://github.com/verityboss99/vendor_sony_tuba/tree/lineage-16.0) |

The product target is `lineage_tuba-user`. This snapshot includes the MT6755 Wi-Fi HAL, lights and power modules, compatibility libraries, init scripts, overlays and SELinux policy.

Reproducing the ROM also requires changes outside this tree. For example, the hotspot fix uses a change in `hardware/interfaces/wifi/1.2/default/wifi_chip.cpp` to select `ap0` for the access point. The kernel provides the tethering netfilter options. Vendor files and release signing keys are outside this repository.

## Downloads

- [LineageOS 16.0 F3112 hotspot-fix release](https://github.com/verityboss99/kernel_sony_tuba/releases/tag/lineage-16.0-20261201-hotspot-fix)
- [XDA discussion](https://xdaforums.com/t/f3112-rom-9-unofficial-lineageos-16-0.4810891/)

## Build the hotspot-fix source configuration

Use an empty directory on a Linux host with Android Pie build dependencies, Git LFS, Android repo, Python 3, brotli, debugfs and curl. The original build used Ubuntu 18.04. This manifest selects the device source commit before these instructions were added. The patch script lives in the manifest checkout.

```bash
repo init -u https://github.com/verityboss99/device_sony_tuba.git -b lineage-16.0 -m patches/manifest.xml --git-lfs
GIT_LFS_SKIP_SMUDGE=1 repo sync -c -j4
git -C external/chromium-webview/prebuilt/arm64 lfs pull
echo '105649baa5fa7f374accdf2d676651c73b3584c9f9c881523e88c1faed6d7aab  external/chromium-webview/prebuilt/arm64/webview.apk' | sha256sum -c -
```

Download the original full ZIP and populate the vendor tree before lunch. Stop on any failed check.

```bash
ota=lineage-16.0-20261201-tuba-user-private-signed-hotspot-fix.zip
curl -fL "https://github.com/verityboss99/kernel_sony_tuba/releases/download/lineage-16.0-20261201-hotspot-fix/$ota" -o "$ota"
python3 vendor/sony/tuba/extract-files.py "$ota"
bash .repo/manifests/patches/apply.sh
source build/envsetup.sh
lunch lineage_tuba-user
mka -j4 target-files-package otatools
```

For a local test OTA, run `mka -j4 bacon` in the same build shell. Use your own signing keys for distribution. A locally signed build has a different signing identity from the published ROM.

## Platform changes

[The patch set](patches/) targets a dedicated F3112 checkout. It changes shared platform code and should be kept separate from builds for other devices.

| Project | Purpose |
| --- | --- |
| [hardware/interfaces](patches/hardware-interfaces.patch) | Select the MediaTek `ap0` hotspot interface, adapt Bluetooth H4, camera HAL1 and sensor service configuration |
| [system/bt](patches/system-bt.patch) | Bluetooth controller compatibility |
| [frameworks/av](patches/frameworks-av.patch) | Legacy camera client and hardware interface |
| [hardware/libhardware](patches/hardware-libhardware.patch) | Legacy audio HAL structure layout |
| [hardware/ril](patches/hardware-ril.patch) | MediaTek radio integration |
| [system/core](patches/system-core.patch) | Separate legacy sdcardfs storage views |
| [build/make](patches/build-make.patch) | Keep system, boot and vendor fingerprints consistent through signing |

The manifest pins WebView 109.0.5414.118 to match the original build input. This historical version is outdated. Review WebView and platform security updates before distributing a new build.

The seven patches were checked against clean copies of the 23 affected source files. The reconstructed vendor payload matched all 577 files in the local build tree. A fresh end-to-end build from this manifest and hotspot testing on that rebuild are still pending.
