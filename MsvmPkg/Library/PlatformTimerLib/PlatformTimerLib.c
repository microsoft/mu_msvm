/** @file
  X64 clock adapter. Initialization is explicit in SEC and constructor-driven later.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <MsvmPlatformTimer.h>
#include <Library/PlatformConfigLib.h>
#include <Library/PlatformTimerLib.h>
#include <MsCpuid.h>

STATIC BOOLEAN                            mInitialized;
STATIC BOOLEAN                            mHvEnabled;
STATIC UEFI_CONFIG_X64_TIMER_INFORMATION  mInformation;

VOID
EFIAPI
InitializePlatformTimer (
  IN UINT32  IsolationType
  )
{
  EFI_STATUS  Status = EFI_SUCCESS;

  switch (IsolationType) {
    case HV_PARTITION_ISOLATION_TYPE_NONE:
      Status = ReadPlatformConfiguration (TRUE, &mHvEnabled, &mInformation);
      break;
    case HV_PARTITION_ISOLATION_TYPE_VBS:
    case HV_PARTITION_ISOLATION_TYPE_SNP:
    case HV_PARTITION_ISOLATION_TYPE_TDX:
      mHvEnabled = TRUE;
      break;
    default:
      Status = EFI_UNSUPPORTED;
      break;
  }

  if (EFI_ERROR (Status)) {
    PlatformConfigFailFast ();
  }

  mInitialized = TRUE;
}

VOID
EFIAPI
InitializePlatformTimerFromCpuid (
  VOID
  )
{
  HV_HYPERVISOR_ISOLATION_CONFIGURATION  Isolation;

  if (mInitialized) {
    return;
  }

  if (RETURN_ERROR (MsGetIsolationConfiguration (&Isolation))) {
    PlatformConfigFailFast ();
  }

  InitializePlatformTimer (Isolation.IsolationType);
}

RETURN_STATUS
EFIAPI
PlatformTimerLibConstructor (
  VOID
  )
{
  InitializePlatformTimerFromCpuid ();
  return RETURN_SUCCESS;
}

CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  )
{
  if (!mInitialized) {
    PlatformConfigFailFast ();
  }

  return mHvEnabled ? NULL : &mInformation;
}

EFI_STATUS
EFIAPI
GetPlatformLocalApicTimerFrequency (
  OUT UINT32  *Frequency
  )
{
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Information = GetPlatformTimerInformation ();

  if (Information == NULL) {
    return EFI_UNSUPPORTED;
  }

  *Frequency = Information->ApicFrequency;
  return EFI_SUCCESS;
}
