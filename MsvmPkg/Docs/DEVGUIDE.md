# MsvmPkg Documentation

MsvmPkg provides UEFI firmware for Microsoft's virtualization platforms, including Hyper-V, OpenVMM, and OpenHCL environments.

## Getting Started

1. **[Building](BUILDING.md)** - Build UEFI firmware images
2. **[Running CI Locally](BUILDING.md#running-ci-checks-locally)** - Run source checks before opening a pull request
3. **[Firmware Deployment](FIRMWARE-DEPLOYMENT.md)** - Load custom firmware on different platforms
4. **[Debugging](DEBUGGING.md)** - Interactive UEFI debugging with WinDbg
5. **[Logging](LOGGING.md)** - Collect UEFI logs and diagnostics
6. **[Advanced](ADVANCED.md)** - Graphics, UEFI Shell, and experimental features

## Platform Support

| Platform | Deployment | Debugging | Logging |
|----------|------------|-----------|---------|
| **Hyper-V** | Registry + File Copy | Named Pipes + TCP | ETW Tracing via EfiDiagnostics, Serial |
| **OpenVMM** | Direct Loading | TCP | EfiDiagnostics, Serial |
| **OpenHCL** | IGVM Build | TCP | kmsg Buffer, Serial |

## When to Use Which Platform

**Use Hyper-V when:**
- Working with Windows production environments
- Testing on Windows 11 24H2+ / Server 2025+
- Need full Windows VM management features
- **Note:** Limited to standard Gen2 VMs (no HCL/CVM support)

**Use OpenVMM when:**
- Developing in WSL/Linux environments
- Need faster iteration cycles
- Want simpler debugging setup
- Testing experimental features

**Use OpenHCL when:**
- Working with hardware-based isolation
- Testing confidential computing scenarios
- Need compatibility with isolated workloads

## SMBIOS Firmware Identity

SMBIOS reports `<name> UEFI <Debug|Release> v<version>`, for example
`Hyper-V UEFI Release v26.0`. The build's `PcdMsvmFirmwareBaseVersion` supplies the
version; Vendor remains `Microsoft Corporation`.

Loaders may supply `UEFI_CONFIG_SMBIOS_FIRMWARE_NAME` (`0x2A`), defined in
[BiosInterface.h](../Include/BiosInterface.h), with a null-terminated printable
ASCII name of at most 32 characters. Pad the record to an 8-byte boundary.
Missing, empty, or invalid name strings fall back to `Hyper-V`; IGVM also keeps
this default. The loader cannot change the build's version or flavor.

The composed string also supplies the Type 1 and Type 3 default versions.
An explicit loader-supplied Type 1 System Version still takes precedence.

## Getting Help

- **Build Issues:** See [BUILDING.md](BUILDING.md)
- **Debug Connection Problems:** See [DEBUGGING.md](DEBUGGING.md)
- **No Log Output:** See [LOGGING.md](LOGGING.md)
