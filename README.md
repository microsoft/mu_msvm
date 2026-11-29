# Project

This repo contains the Msvm firmware project for virtual machines running with
the Microsoft hypervisor.

This repository is built on top of Project Mu.  Please see Project Mu for details https://microsoft.github.io/mu

## Developer Guide

See the [developer guide](MsvmPkg/Docs/DEVGUIDE.md) and in particular the getting started section.

## Firmware Artifacts

Patina and Legacy C Core CI names firmware artifacts using this case-sensitive format:

```text
firmware-<TARGET>-<ARCH>-<TOOLCHAIN>[-legacy]
```

GitHub release assets use the same name with a `.tar.gz` suffix. Consumers such as
OpenVMM should select an exact asset name from a specific release tag. For example:

```text
firmware-RELEASE-X64-CLANGPDB.tar.gz
firmware-RELEASE-X64-CLANGPDB-legacy.tar.gz
```

The Rust Patina DXE core is the default and uses the unsuffixed name. The legacy
C DXE core adds `-legacy`;
the brackets above indicate an optional suffix and are not part of the name.
`TOOLCHAIN` identifies the EDK II toolchain; the Patina core is supplied as a
prebuilt dependency. Both `DEBUG` and `RELEASE` targets are built for each of these
combinations:

| Architecture | Toolchain | DXE Core |
| --- | --- | --- |
| X64 | CLANGPDB | C, Patina |
| AARCH64 | CLANGPDB | C, Patina |

Each firmware archive contains `FV/MSVM.fd` and the `MAP/` and `PDB/` symbol
directories. CI build logs use the same variant suffix with a `logs-` prefix and
are not included in releases. Releases are published after successful main-branch
push validation, including OpenVMM boot tests of all X64 variants.

Unsuffixed assets now contain Patina instead of the C core. Consumers that need
the C core must add `-legacy` to their asset selection for new releases. Consumers
using the former `-patina` suffix should switch to the unsuffixed names. Consumers
using boolean-suffixed names must also update their selection for new releases.
Existing release assets retain their names. Archive contents are unchanged.

## Unenlightened X64 Timers

X64 firmware can use loader-supplied TSC and local APIC frequencies instead
of the Hyper-V reference counter and SynIC timer. Build one image without a
frequency-specific macro:

```text
stuart_build -c MsvmPkg/PlatformBuild.py TARGET=RELEASE TOOL_CHAIN_TAG=CLANGPDB BLD_*_USE_LEGACY_C_CORE=TRUE
```

For ordinary X64 boots, `HvDisabled` (bit 34) in the existing
`UEFI_CONFIG_FLAGS` record selects unenlightened operation. A clear bit or
absent flags record preserves the legacy Hyper-V/MSHV default. Disabling
Hyper-V requires timer information; CPUID does not select the ordinary
platform. CVMs retain their existing configuration and timer paths.
The timer selector and PEI share `MsGetIsolationConfiguration()`, a PCD-free,
timer-free CPUID probe that recognizes NONE/VBS/SNP/TDX and rejects unknown
isolation types.

The loader supplies `UEFI_CONFIG_X64_TIMER_INFORMATION` (type `0x29`, 24 bytes)
anywhere after the configuration blob's `StructureCount` record. It contains
a 64-bit TSC frequency, a 32-bit undivided local APIC frequency, and a zero
reserved field. Both frequencies are in Hz and must match the platform. TSC
must be at least 10 MHz and an exact multiple of 10 MHz; APIC must be nonzero.
The firmware validates and captures these inputs without PEI services.

Before SEC entry, the loader must populate the complete configuration blob,
make all `StructureCount.TotalConfigBlobSize` bytes readable through the
initial firmware mapping, and preserve the blob unchanged for the firmware's
lifetime. `PlatformConfigLib` provides the same phase-independent address to
SEC-time timer consumers and PEI. The early reader walks only record headers,
checks their lengths and the total count/size, skips unrelated records, and
rejects duplicate or malformed flags/timer input and missing clocks when
Hyper-V is disabled. Failure diagnostics write directly to the BIOS device
without timestamped logging. It relies on the loader's
readable-extent guarantee; it does not discover RAM backing. PEI subsequently
validates the complete configuration and checks the captured timer values.

OpenVMM reads the guest-visible clocks from its `virt` partition capabilities
and supplies the opt-out flag and timer record automatically:

```text
--hypervisor strudel --no-hv --no-vmbus --uefi firmware=path/to/MSVM.fd
```

Strudel reports a 1 GHz TSC and a 100 MHz undivided local APIC clock. Backends
that cannot report both clocks cannot use this unenlightened profile.
The record requires X64 firmware interface 2.1 within supported major 2.
Support is platform functionality, independent of DXE core selection; there
is no separate timer capability bit. Hyper-V launches retain their reference
counter and SynIC timer, with no timer record. Unenlightened X64 fails explicitly
when its clock input is missing or malformed. The old
`BLD_*_GENERIC_TSC_FREQUENCY` build option has been removed.

The local APIC driver and nested interrupt/TPL support live in
[`VmPlatformPkg`](VmPlatformPkg/README.md), retain their BSD notices, and come
from EDK2 commit `17f52bba035cfa5a18b8a8bf3e88e46bcb0da069`. MSVM-specific
timer configuration parsing and the `PlatformTimerLib` implementation remain
in `MsvmPkg`. AArch64 already uses the architectural virtual counter and timer
and does not need the X64 record.

The early parser and selector have host-only tests. On ARM64 Linux, run:

```bash
clang -std=c11 -Wall -Wextra -Werror -fshort-wchar \
  -I MU_BASECORE/MdePkg/Include -I MU_BASECORE/MdePkg/Include/AArch64 \
  -I MsvmPkg/Include MsvmPkg/Library/PlatformTimerLib/Parse.c \
  MsvmPkg/Library/PlatformTimerLib/UnitTest/TimerConfigTest.c -o /tmp/timer-config-tests
/tmp/timer-config-tests

clang -std=c11 -Wall -Wextra -Werror -fshort-wchar -include Base.h \
  -D_PCD_VALUE_PcdBiosBaseAddress=0x28 \
  -I MU_BASECORE/MdePkg/Include -I MU_BASECORE/MdePkg/Include/X64 \
  -I MsvmPkg/Include -I VmPlatformPkg/Include \
  MsvmPkg/Library/MsBaseLib/Cpuid.c \
  MsvmPkg/Library/PlatformTimerLib/Parse.c \
  MsvmPkg/Library/PlatformTimerLib/UnitTest/SelectorTest.c -o /tmp/platform-selector-tests
/tmp/platform-selector-tests
```

## Contributing

This project welcomes [contributions](MsvmPkg/Docs/CONTRIBUTING.md) and suggestions.  Most contributions require you to agree to a
Contributor License Agreement (CLA) declaring that you have the right to, and actually do, grant us
the rights to use your contribution. For details, visit [Contributor License Agreements](https://cla.opensource.microsoft.com).

When you submit a pull request, a CLA bot will automatically determine whether you need to provide
a CLA and decorate the PR appropriately (e.g., status check, comment). Simply follow the instructions
provided by the bot. You will only need to do this once across all repos using our CLA.

This project has adopted the [Microsoft Open Source Code of Conduct](https://opensource.microsoft.com/codeofconduct/).
For more information see the [Code of Conduct FAQ](https://opensource.microsoft.com/codeofconduct/faq/) or
contact [opencode@microsoft.com](mailto:opencode@microsoft.com) with any additional questions or comments.

## Trademarks

This project may contain trademarks or logos for projects, products, or services. Authorized use of Microsoft
trademarks or logos is subject to and must follow
[Microsoft's Trademark & Brand Guidelines](https://www.microsoft.com/legal/intellectualproperty/trademarks/usage/general).
Use of Microsoft trademarks or logos in modified versions of this project must not cause confusion or imply Microsoft sponsorship.
Any use of third-party trademarks or logos are subject to those third-party's policies.

