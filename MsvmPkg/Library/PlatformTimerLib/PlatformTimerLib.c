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

STATIC BOOLEAN                            mInitialized;
STATIC BOOLEAN                            mGeneric;
STATIC UEFI_CONFIG_X64_TIMER_INFORMATION  mInformation;

STATIC
BOOLEAN
IsIsolatedPartition (
  VOID
  )
{
  HV_CPUID_RESULT  Result;

  // CPUID is used only to preserve the separate CVM configuration path.
  AsmCpuid (HvCpuIdFunctionVersionAndFeatures, &Result.AsUINT32[0], &Result.AsUINT32[1], &Result.AsUINT32[2], &Result.AsUINT32[3]);
  if (!Result.VersionAndFeatures.HypervisorPresent) {
    return FALSE;
  }

  AsmCpuid (HvCpuIdFunctionHvInterface, &Result.AsUINT32[0], &Result.AsUINT32[1], &Result.AsUINT32[2], &Result.AsUINT32[3]);
  if (Result.HvInterface.Interface != HvMicrosoftHypervisorInterface) {
    return FALSE;
  }

  AsmCpuid (HvCpuIdFunctionMsHvFeatures, &Result.AsUINT32[0], &Result.AsUINT32[1], &Result.AsUINT32[2], &Result.AsUINT32[3]);
  if (!Result.MsHvFeatures.PartitionPrivileges.Isolation) {
    return FALSE;
  }

  AsmCpuid (HvCpuidFunctionMsHvIsolationConfiguration, &Result.AsUINT32[0], &Result.AsUINT32[1], &Result.AsUINT32[2], &Result.AsUINT32[3]);
  return Result.MsHvIsolationConfiguration.IsolationType != HV_PARTITION_ISOLATION_TYPE_NONE;
}

CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  )
{
  BOOLEAN                            HvEnabled;
  CONST UEFI_CONFIG_STRUCTURE_COUNT  *ConfigBlob;
  EFI_STATUS                         Status;

  if (!mInitialized) {
    if (!IsIsolatedPartition ()) {
      ConfigBlob = (CONST VOID *)(UINTN)GetPlatformConfigBlobAddress ();
      // The loader guarantees this entire declared extent is readable at SEC entry.
      Status = ParsePlatformConfiguration (
                 ConfigBlob,
                 ConfigBlob->TotalConfigBlobSize,
                 &HvEnabled,
                 &mInformation
                 );
      if (EFI_ERROR (Status)) {
        STATIC CONST CHAR8  Message[]       = "Invalid X64 platform/timer configuration\n";
        BOOLEAN             InterruptState  = SaveAndDisableInterrupts ();
        UINTN               BiosBaseAddress = FixedPcdGet32 (PcdBiosBaseAddress);

        // Bypass timestamped logging while the clock selection is unresolved.
        IoWrite32 (BiosBaseAddress, BiosDebugOutputString);
        IoWrite32 (BiosBaseAddress + 4, (UINT32)(UINTN)Message);
        SetInterruptState (InterruptState);
        CpuDeadLoop ();
      }

      mGeneric = !HvEnabled;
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
