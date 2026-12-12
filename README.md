# Sony Xperia XA Dual (tuba) · LineageOS 16.0

Unofficial Android 9 device configuration for the **F3112** dual-SIM model. Based on [SonyCustoms/device_sony_tuba](https://github.com/SonyCustoms/device_sony_tuba/tree/oreo), with the original commit history preserved.

## Source layout

| Path | Source |
| --- | --- |
| `device/sony/tuba` | This repository, branch `lineage-16.0` |
| `kernel/sony/tuba` | [Kernel for the hotspot-fix build](https://github.com/verityboss99/kernel_sony_tuba/tree/lineage-16.0-20261201-hotspot-fix), configuration `tubads_defconfig` |
| `vendor/sony/tuba` | Separate vendor tree with proprietary files and `tuba-vendor.mk` |

The product target is `lineage_tuba-user`. This snapshot includes the MT6755 Wi-Fi HAL, lights and power modules, compatibility libraries, init scripts, overlays and SELinux policy.

Reproducing the ROM also requires changes outside this tree. For example, the hotspot fix uses a change in `hardware/interfaces/wifi/1.2/default/wifi_chip.cpp` to select `ap0` for the access point. The kernel provides the tethering netfilter options. Vendor files and release signing keys are outside this repository.

## Downloads

- [LineageOS 16.0 F3112 hotspot-fix release](https://github.com/verityboss99/kernel_sony_tuba/releases/tag/lineage-16.0-20261201-hotspot-fix)
- [XDA discussion](https://xdaforums.com/t/f3112-rom-9-unofficial-lineageos-16-0.4810891/)
