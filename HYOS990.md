# HyOS990 kernel (LineageOS base)

## Credits: LineageOS

This kernel **is the LineageOS kernel** for the Exynos 990 Galaxy S20 family
(`android_kernel_samsung_universal9830`), maintained by the LineageOS project and its device
maintainers, on top of Samsung's open-source release. All the work of bringing this kernel to a
modern Android belongs to them; HyOS990 only adds the patch series described below. Thank you,
LineageOS.

- Source: https://github.com/LineageOS/android_kernel_samsung_universal9830
- Base commit: `97369af7bbd66581d3e993fea083f3eed02d3c20`
- LineageOS: https://lineageos.org

Please report problems of this branch to HyOS990, not to LineageOS: the HyOS990 patches change the
kernel's behaviour.

## About

Kernel of HyOS990, the HyperOS port for the Samsung Galaxy S20+ (Exynos 990: `y2s` SM-G986B,
`y2slte` SM-G985F). Since 29/11/2026 this `lineage` branch is the main kernel of the project; the
older `cip-merge` (Samsung source with CIP) and `master` branches are kept for reference.

## Layout of the branch

1. `LineageOS android_kernel_samsung_universal9830 at 97369af7bbd6`: the tree of
   https://github.com/LineageOS/android_kernel_samsung_universal9830 commit
   `97369af7bbd66581d3e993fea083f3eed02d3c20`, without its history.
2. One commit per patch of the HyOS990 series (`patches/kernel/lineage/` in the HyOS990
   repository, applied in the same order as `scripts/lineage_kernel.sh` does). The resulting tree is
   identical to the one the released kernels are built from.

## Build

The HyOS990 builder does it: `scripts/lineage_kernel.sh <y2s|y2slte>` (pinned source, the series,
Android Clang/LLVM 14 r450784d, `exynos9830_defconfig` + `<device>.config` + `hyos990.config`,
`Image`, DTB image and DTBO). By hand, with that toolchain:

```
make O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 exynos9830_defconfig y2slte.config hyos990.config
make O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 -j"$(nproc)"
```

## Contents of the series

A/B slot selection from `misc`, Xiaomi `hypsys_netlink` and `thermal_message`, KernelSU-Next
(legacy branch) with manual hooks, the CACHE log collector and boot timer, failures to recovery,
kexec support for the ShitBootloader, `hyperos_perf` (HyperOS perf hints on the Exynos controls),
the Xiaomi Millet frozen framework and pmucal/power domain fixes for kexec boots. Details per
patch in `patches/kernel/lineage/README.md` of the HyOS990 repository.

## License and credits

GPL-2.0, like the Linux kernel. Third-party work in this branch:

- LineageOS and Samsung: the base tree.
- KernelSU-Next (https://github.com/KernelSU-Next/KernelSU-Next, legacy branch `e5f5ec998de8`),
  GPL-2.0, in `drivers/kernelsu`, with its own license file.
- Xiaomi: Millet frozen framework, adapted from the Xiaomi sm8250 kernel sources (GPL-2.0), and the
  `hypsys_netlink`/`thermal_message` interfaces.
- ExtremeKRNL/ExtremeXT and Salvo Giangreco's UN1CA (ShitStockMod fork): origin of several patches
  of the earlier series that this series ports (listed per patch in the series README).
