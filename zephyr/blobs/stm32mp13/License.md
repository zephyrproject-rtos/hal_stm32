<!-- SPDX-FileCopyrightText: Copyright (c) STMicroelectronics -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->

# Licenses

This repository is an **aggregate**. The binaries in [flash_binaries](https://github.com/STMicroelectronics/STM32MPU-prebuilt-binaries/tree/53f2bbabad87039a3876bf89aea0484d2ba1af1a/flash_binaries) are compiled from third-party open source projects. They are **not** licensed as a whole under a single license: each component keeps the license of its upstream project.

The license of each file is declared in [REUSE.toml](https://github.com/STMicroelectronics/STM32MPU-prebuilt-binaries/blob/53f2bbabad87039a3876bf89aea0484d2ba1af1a/REUSE.toml) using SPDX identifiers, and the full license texts are in the files of this folder (`BSD-2-Clause.txt`, `BSD-3-Clause.txt` and `GPL-2.0-or-later.txt`).

## Documentation

`README.md`, `License.md`, `REUSE.toml` and `flash_binaries/Version.md` are licensed under BSD-3-Clause.

## Binaries

| Files | Content | Licenses (SPDX) |
|---|---|---|
| `flash_binaries/tf-a-*.stm32` | TF-A BL2 | BSD-3-Clause |
| `flash_binaries/fip-*-optee-programmer-usb.bin` | OP-TEE (BL32), U-Boot (BL33), TF-A BL31 (STM32MP2 only) and device trees | OP-TEE: BSD-2-Clause and BSD-3-Clause<br>TF-A: BSD-3-Clause<br>U-Boot: GPL-2.0-or-later |

The licenses above are the ones of the main upstream projects. These projects embed code from other projects (for example libfdt, libtomcrypt, bget, zlib), which keep their own license as documented in the upstream source trees. The complete list of licenses for OpenSTLinux is available at <https://wiki.st.com/stm32mpu/wiki/OpenSTLinux_licenses>.

## Corresponding source code

U-Boot is licensed under GPL-2.0-or-later. The source code corresponding to the binaries is available at the following locations; the exact tags and commits are listed in [flash_binaries/Version.md](https://github.com/STMicroelectronics/STM32MPU-prebuilt-binaries/blob/53f2bbabad87039a3876bf89aea0484d2ba1af1a/flash_binaries/Version.md#source-code).

| Component | Source |
|---|---|
| TF-A | <https://github.com/STMicroelectronics/arm-trusted-firmware> |
| OP-TEE | <https://github.com/STMicroelectronics/optee_os> |
| U-Boot | <https://github.com/STMicroelectronics/u-boot> |
