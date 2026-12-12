# Sony Xperia XA Dual (tuba) · LineageOS 16.0

Unofficial Android 9 device configuration for the **F3112** dual-SIM model. Based on [SonyCustoms/device_sony_tuba](https://github.com/SonyCustoms/device_sony_tuba/tree/oreo), with the original commit history preserved.

Building with an AI coding agent? Start with [the copyable prompt and build checks](#instructions-for-ai-agents).

## Source layout

| Path | Source |
| --- | --- |
| `device/sony/tuba` | This repository, branch `lineage-16.0` |
| `kernel/sony/tuba` | [Kernel for the hotspot-fix build](https://github.com/verityboss99/kernel_sony_tuba/tree/lineage-16.0-20261201-hotspot-fix), configuration `tubads_defconfig` |
| `vendor/sony/tuba` | [Vendor makefiles and prebuilt blobs](https://github.com/verityboss99/vendor_sony_tuba/tree/lineage-16.0) |

The product target is `lineage_tuba-user`. This snapshot includes the MT6755 Wi-Fi HAL, lights and power modules, compatibility libraries, init scripts, overlays and SELinux policy.

Reproducing the ROM also requires changes outside this tree. For example, the hotspot fix uses a change in `hardware/interfaces/wifi/1.2/default/wifi_chip.cpp` to select `ap0` for the access point. The kernel provides the tethering netfilter options. Vendor files and release signing keys are outside this repository.

## Downloads

- [LineageOS 16.0 F3112 hotspot-fix release](https://github.com/verityboss99/kernel_sony_tuba/releases/tag/lineage-16.0-20261201-hotspot-fix)
- [XDA discussion](https://xdaforums.com/t/f3112-rom-9-unofficial-lineageos-16-0.4810891/)

## Build the hotspot-fix source configuration

Use an empty directory on a Linux host with Android Pie build dependencies, Git LFS, Android repo and Python 3. The original build used Ubuntu 18.04. This manifest selects the device source commit before these instructions were added. The patch script lives in the manifest checkout.

```bash
repo init -u https://github.com/verityboss99/device_sony_tuba.git -b lineage-16.0 -m patches/manifest.xml --git-lfs
GIT_LFS_SKIP_SMUDGE=1 repo sync -c -j4
git -C external/chromium-webview/prebuilt/arm64 lfs pull
echo '105649baa5fa7f374accdf2d676651c73b3584c9f9c881523e88c1faed6d7aab  external/chromium-webview/prebuilt/arm64/webview.apk' | sha256sum -c -
```

The manifest syncs all 570 vendor blobs directly. No ROM ZIP or extraction step is required. Verify the files and apply the platform patches before building. Stop if any check fails.

```bash
(cd vendor/sony/tuba && awk '{print $1 "  " $3}' proprietary-files.txt | sha256sum --check --quiet)
bash .repo/manifests/patches/apply.sh
source build/envsetup.sh
lunch lineage_tuba-user
mka -j4 target-files-package otatools
```

For a local test OTA, run `mka -j4 bacon` in the same build shell. Use your own signing keys for distribution. A locally signed build has a different signing identity from the published ROM.

## Instructions for AI agents

Copy this prompt into your coding agent and replace the bracketed fields. Give the agent access to the Linux build directory. Building the ROM requires no phone access.

> Build [ROM name, Android version and branch] for the Sony Xperia XA Dual F3112 (`tuba`, MT6755) in [absolute workspace path]. Read https://github.com/verityboss99/device_sony_tuba/blob/lineage-16.0/README.md first. Inspect the checkout and available disk space and RAM before syncing. Preserve existing work. For LineageOS 16.0, follow the pinned manifest and build instructions. For another ROM, use a separate checkout and explain which changes need porting. Build a local test ZIP. Report the source revisions, changes, tests, ZIP path and SHA-256, or the first build error and what you tried. Leave flashing, wiping, release signing and publishing to me unless I explicitly request them.

### Working in a LineageOS 16.0 checkout

1. **Identify the source root.** Look for `.repo/` and `build/envsetup.sh`. A clone of this device repository alone lacks the Android platform. For an existing checkout, inspect `repo status` before syncing. Keep local changes, including previously applied platform patches. Read the current guide in `.repo/manifests/README.md` when using this manifest. The pinned `device/sony/tuba` revision predates the guide.
2. **Verify the inputs.** Follow the [build steps](#build-the-hotspot-fix-source-configuration) from the source root. The vendor binaries arrive through `repo sync`. A tiny text file in place of `webview.apk` may be a Git LFS pointer. Repeat the WebView pull and checksum before building. Keep the release signing keys out of the checkout and logs.
3. **Check the patches.** The script checks all seven projects before applying changes and skips patches already present. If a patch fails, compare that project's HEAD and local diff with its revision in `.repo/manifests/patches/manifest.xml`. For example, inspect `git -C hardware/interfaces diff -- wifi/1.2/default/wifi_chip.cpp`. Resolve the mismatch before continuing. Avoid discarding changes or silently skipping a patch.
4. **Build and diagnose.** Run environment setup, lunch and build commands in the same Bash session. Reduce parallelism if memory is tight. If the build stops, save the log and find the first failing command and its diagnostic. Fix one cause at a time and rerun the failed target. Preserve SELinux enforcing and the device permission rules.
5. **Verify the result.** After `mka bacon`, identify the ZIP produced by this run under `$ANDROID_PRODUCT_OUT`. Run `unzip -t "$zip"` and `sha256sum "$zip"` with `zip` set to that file. Record any local edits alongside the manifest revision. Report compilation, ZIP integrity, boot and hardware tests separately. Mark checks you could not run as untested.

### Porting to another ROM

Start from the target ROM's own manifest in a separate directory. This manifest selects LineageOS 16.0 platform sources. Use a supported device on the target branch as a reference for product registration, inherited configuration and lunch targets. Compare [AndroidProducts.mk](AndroidProducts.mk), [lineage_tuba.mk](lineage_tuba.mk), [device.mk](device.mk) and [BoardConfig.mk](BoardConfig.mk) before changing product names. Keep the F3112 dual-SIM configuration separate from single-SIM experiments.

Review each [platform change](#platform-changes) against the target branch. A newer Android release may have different HAL interfaces, SELinux requirements and kernel expectations. Check whether each fix is already present or needs adaptation before applying it.

For example, the hotspot relies on the Wi-Fi HAL selecting `ap0`, the tethering overlay matching it, hostapd capabilities in `config.fs` and netfilter support in `tubads_defconfig`. If hardware testing is authorized, connect a second device and verify it gets an IP address and can reach the internet over the phone's mobile data. Record whether each step worked.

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
