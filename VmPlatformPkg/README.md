# VM Platform Components

This package contains reusable, upstream-derived virtual-machine components,
separate from MSVM configuration and Hyper-V support.

`GenericLocalApicTimerDxe` and `NestedInterruptTplLib`, including its public
header, originate from EDK2 commit
`17f52bba035cfa5a18b8a8bf3e88e46bcb0da069` in `OvmfPkg`. Their BSD license
notices are preserved. The local APIC driver uses `PlatformTimerLib` to obtain
the platform's undivided APIC frequency or decline installation; it does not
parse MSVM configuration or discover clocks from host CPUID.

The MSVM implementation of `PlatformTimerLib` remains in `MsvmPkg`. Future
upstream synchronization should preserve this platform-library boundary.
