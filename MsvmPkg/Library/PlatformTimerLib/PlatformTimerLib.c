/** @file
  Select the X64 timer profile from immutable loader input.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Hv/HvGuestCpuid.h>
#include <MsvmPlatformTimer.h>
#include <Library/PlatformConfigLib.h>
#include <Library/PlatformTimerLib.h>
#include <MsCpuid.h>

STATIC BOOLEAN                            mInitialized;
STATIC BOOLEAN                            mGeneric;
STATIC UEFI_CONFIG_X64_TIMER_INFORMATION  mInformation;

CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  )
{
  BOOLEAN                                HvEnabled;
  CONST UEFI_CONFIG_STRUCTURE_COUNT      *ConfigBlob;
  EFI_STATUS                             Status;
  HV_HYPERVISOR_ISOLATION_CONFIGURATION  Isolation;

  if (!mInitialized) {
    Status = MsGetIsolationConfiguration (&Isolation);
    if (!EFI_ERROR (Status) && (Isolation.IsolationType == HV_PARTITION_ISOLATION_TYPE_NONE)) {
      ConfigBlob = (CONST VOID *)(UINTN)GetPlatformConfigBlobAddress ();
      // The loader guarantees this entire declared extent is readable at SEC entry.
      Status = ParsePlatformConfiguration (
                 ConfigBlob,
                 ConfigBlob->TotalConfigBlobSize,
                 &HvEnabled,
                 &mInformation
                 );
      if (!EFI_ERROR (Status)) {
        mGeneric = !HvEnabled;
      }
    }

    if (EFI_ERROR (Status)) {
      STATIC CONST CHAR8  Message[]       = "Invalid X64 isolation/platform/timer configuration\n";
      BOOLEAN             InterruptState  = SaveAndDisableInterrupts ();
      UINTN               BiosBaseAddress = FixedPcdGet32 (PcdBiosBaseAddress);

      // Bypass timestamped logging while the clock selection is unresolved.
      IoWrite32 (BiosBaseAddress, BiosDebugOutputString);
      IoWrite32 (BiosBaseAddress + 4, (UINT32)(UINTN)Message);
      SetInterruptState (InterruptState);
      CpuDeadLoop ();
    }

    mInitialized = TRUE;
  }

  return mGeneric ? &mInformation : NULL;
}

BOOLEAN
EFIAPI
IsPlatformHyperVEnabled (
  VOID
  )
{
  return GetPlatformTimerInformation () == NULL;
}

EFI_STATUS
EFIAPI
GetPlatformLocalApicTimerFrequency (
  OUT UINT32  *Frequency
  )
{
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Information;

  Information = GetPlatformTimerInformation ();
  if (Information == NULL) {
    return EFI_UNSUPPORTED;
  }

  *Frequency = Information->ApicFrequency;
  return EFI_SUCCESS;
}
