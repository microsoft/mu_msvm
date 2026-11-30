/** @file
  Locate the immutable loader configuration before PEI services are available.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Library/PcdLib.h>
#include <Library/PlatformConfigLib.h>
#include <UefiConstants.h>
#include <Library/BaseLib.h>
#include <Library/IoLib.h>

UINT64
EFIAPI
GetPlatformConfigBlobAddress (
  VOID
  )
{
 #if defined (MDE_CPU_X64)
  return FixedPcdGet64 (PcdFdBaseAddress) +
         FixedPcdGet32 (PcdFdSize) +
         SIZE_4KB * MISC_PAGE_COUNT_TOTAL;
 #elif defined (MDE_CPU_AARCH64)
  return FixedPcdGet64 (PcdSystemMemoryBaseAddress);
 #else
  #error unsupported architecture
 #endif
}

EFI_STATUS
EFIAPI
ReadPlatformConfiguration (
  IN BOOLEAN                             LegacyHvEnabled,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information OPTIONAL
  )
{
  CONST UEFI_CONFIG_STRUCTURE_COUNT  *Count = (CONST VOID *)(UINTN)GetPlatformConfigBlobAddress ();

  return ParsePlatformConfiguration (
           Count,
           Count->TotalConfigBlobSize,
 #if defined (MDE_CPU_X64)
           TRUE,
 #else
           FALSE,
 #endif
           LegacyHvEnabled,
           HvEnabled,
           Information
           );
}

VOID
EFIAPI
PlatformConfigFailFast (
  VOID
  )
{
  STATIC CONST CHAR8  Message[]      = "Invalid early platform configuration\n";
  UINTN               Base           = FixedPcdGet32 (PcdBiosBaseAddress);
  BOOLEAN             InterruptState = SaveAndDisableInterrupts ();

 #if defined (MDE_CPU_X64)
  IoWrite32 (Base, BiosDebugOutputString);
  IoWrite32 (Base + 4, (UINT32)(UINTN)Message);
 #else
  MmioWrite32 (Base, BiosDebugOutputString);
  MmioWrite32 (Base + 4, (UINT32)(UINTN)Message);
 #endif
  SetInterruptState (InterruptState);
  CpuDeadLoop ();
}
