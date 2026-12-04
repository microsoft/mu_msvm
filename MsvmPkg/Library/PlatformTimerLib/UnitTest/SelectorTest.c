/** @file
  Host-only tests of early platform selection and timer-free failure reporting.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/TimerLib.h>
#include <Hv/HvGuestMsr.h>
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "../PlatformTimerLib.c"

STATIC struct {
  UEFI_CONFIG_STRUCTURE_COUNT          Count;
  UEFI_CONFIG_FLAGS                    Flags;
  UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
} mBlob;
STATIC BOOLEAN                                mHypervisorPresent;
STATIC BOOLEAN                                mMicrosoftInterface;
STATIC BOOLEAN                                mIsolationPrivilege;
STATIC HV_HYPERVISOR_ISOLATION_CONFIGURATION  mIsolationConfiguration;
STATIC UINTN                                  mConfigReads;
STATIC UINTN                                  mDiagnosticWrites;
STATIC UINTN                                  mCpuidReads;
STATIC jmp_buf                                mFailure;

RETURN_STATUS EFIAPI
HvTimerLibConstructor (
  VOID
  );

UINT64
EFIAPI
AsmReadTsc (
  VOID
  )
{
  return 2000000000;
}

UINT64
EFIAPI
AsmReadMsr64 (
  IN UINT32  Index
  )
{
  assert (Index == HvSyntheticMsrTimeRefCount);
  return 1234;
}

UINT64
EFIAPI
DivU64x64Remainder (
  IN UINT64   Dividend,
  IN UINT64   Divisor,
  OUT UINT64  *Remainder OPTIONAL
  )
{
  if (Remainder != NULL) {
    *Remainder = Dividend % Divisor;
  }

  return Dividend / Divisor;
}

VOID
EFIAPI
CpuPause (
  VOID
  )
{
}

UINT32
EFIAPI
AsmCpuid (
  IN UINT32   Index,
  OUT UINT32  *Eax,
  OUT UINT32  *Ebx,
  OUT UINT32  *Ecx,
  OUT UINT32  *Edx
  )
{
  HV_CPUID_RESULT  Result = { 0 };

  mCpuidReads++;

  switch (Index) {
    case HvCpuIdFunctionVersionAndFeatures:
      Result.VersionAndFeatures.HypervisorPresent = mHypervisorPresent;
      break;
    case HvCpuIdFunctionHvInterface:
      Result.HvInterface.Interface = mMicrosoftInterface ? HvMicrosoftHypervisorInterface : 0;
      break;
    case HvCpuIdFunctionMsHvFeatures:
      Result.MsHvFeatures.PartitionPrivileges.Isolation = mIsolationPrivilege;
      break;
    case HvCpuidFunctionMsHvIsolationConfiguration:
      Result.MsHvIsolationConfiguration = mIsolationConfiguration;
      break;
    default:
      assert (0);
  }

  *Eax = Result.AsUINT32[0];
  *Ebx = Result.AsUINT32[1];
  *Ecx = Result.AsUINT32[2];
  *Edx = Result.AsUINT32[3];
  return Index;
}

EFI_STATUS
EFIAPI
ReadPlatformConfiguration (
  IN BOOLEAN                             LegacyHvEnabled,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  )
{
  mConfigReads++;
  return ParsePlatformConfiguration (&mBlob, sizeof (mBlob), TRUE, LegacyHvEnabled, HvEnabled, Information);
}

VOID
EFIAPI
PlatformConfigFailFast (
  VOID
  )
{
  mDiagnosticWrites++;
  longjmp (mFailure, 1);
}

STATIC
VOID
Reset (
  BOOLEAN  HypervisorPresent
  )
{
  memset (&mBlob, 0, sizeof (mBlob));
  mBlob.Count.Header.Type         = UefiConfigStructureCount;
  mBlob.Count.Header.Length       = sizeof (mBlob.Count);
  mBlob.Count.TotalStructureCount = 3;
  mBlob.Count.TotalConfigBlobSize = sizeof (mBlob);
  mBlob.Flags.Header.Type         = UefiConfigFlags;
  mBlob.Flags.Header.Length       = sizeof (mBlob.Flags);
  mBlob.Flags.Flags.HvDisabled    = 1;
  mBlob.Timer.Header.Type         = UefiConfigX64TimerInformation;
  mBlob.Timer.Header.Length       = sizeof (mBlob.Timer);
  mBlob.Timer.TscFrequency        = 1000000000;
  mBlob.Timer.ApicFrequency       = 100000000;
  mHypervisorPresent              = HypervisorPresent;
  mMicrosoftInterface             = HypervisorPresent;
  mIsolationPrivilege             = FALSE;
  memset (&mIsolationConfiguration, 0, sizeof (mIsolationConfiguration));
  mConfigReads      = 0;
  mDiagnosticWrites = 0;
  mInitialized      = FALSE;
  mHvEnabled        = TRUE;
  mCpuidReads       = 0;
}

int
main (
  void
  )
{
  UINT32  Frequency;

  for (UINTN Hypervisor = 0; Hypervisor < 2; Hypervisor++) {
    Reset ((BOOLEAN)Hypervisor);
    assert (PlatformTimerLibConstructor () == RETURN_SUCCESS);
    assert (HvTimerLibConstructor () == RETURN_SUCCESS);
    UINTN  CpuidReads = mCpuidReads;
    assert (GetPlatformTimerInformation () != NULL);
    assert (GetPerformanceCounter () == 20000000);
    assert (GetPlatformLocalApicTimerFrequency (&Frequency) == EFI_SUCCESS);
    assert (Frequency == 100000000);
    mBlob.Timer.TscFrequency = 2000000000;
    assert (GetPlatformTimerInformation ()->TscFrequency == 1000000000);
    assert ((mConfigReads == 1) && (mDiagnosticWrites == 0));
    assert (mCpuidReads == CpuidReads);

    Reset ((BOOLEAN)Hypervisor);
    mBlob.Flags.Flags.HvDisabled = 0;
    InitializePlatformTimerFromCpuid ();
    assert (GetPlatformTimerInformation () == NULL);
    assert (GetPerformanceCounter () == 1234);
    assert (GetPlatformLocalApicTimerFrequency (&Frequency) == EFI_UNSUPPORTED);
    assert (mConfigReads == 1);

    Reset ((BOOLEAN)Hypervisor);
    mBlob.Count.TotalStructureCount = 1;
    mBlob.Count.TotalConfigBlobSize = sizeof (mBlob.Count);
    InitializePlatformTimerFromCpuid ();
    assert (GetPlatformTimerInformation () == NULL);
    assert (GetPerformanceCounter () == 1234);
    assert (mConfigReads == 1);
  }

  for (UINT32 Isolation = HV_PARTITION_ISOLATION_TYPE_VBS; Isolation <= HV_PARTITION_ISOLATION_TYPE_TDX; Isolation++) {
    Reset (TRUE);
    mIsolationPrivilege                   = TRUE;
    mIsolationConfiguration.IsolationType = Isolation;
    mBlob.Count.Header.Length             = 0;
    // SEC initializes from its register handoff, before CPUID is safe.
    InitializePlatformTimer (Isolation);
    assert (GetPlatformTimerInformation () == NULL);
    assert (mCpuidReads == 0);
    assert ((mConfigReads == 0) && (mDiagnosticWrites == 0));

    Reset (TRUE);
    mIsolationPrivilege                   = TRUE;
    mIsolationConfiguration.IsolationType = Isolation;
    mBlob.Count.Header.Length             = 0;
    InitializePlatformTimerFromCpuid ();
    assert (GetPlatformTimerInformation () == NULL);
    assert ((mCpuidReads == 4) && (mConfigReads == 0));
  }

  Reset (TRUE);
  mIsolationPrivilege = TRUE;
  InitializePlatformTimerFromCpuid ();
  assert (GetPlatformTimerInformation () != NULL);
  assert (mConfigReads == 1);

  for (UINTN MissingTimer = 0; MissingTimer < 2; MissingTimer++) {
    Reset (FALSE);
    if (MissingTimer) {
      mBlob.Count.TotalStructureCount = 2;
      mBlob.Count.TotalConfigBlobSize = sizeof (mBlob.Count) + sizeof (mBlob.Flags);
    } else {
      mBlob.Flags.Header.Length = 8;
    }

    if (setjmp (mFailure) == 0) {
      InitializePlatformTimerFromCpuid ();
      assert (0);
    }

    assert (!mInitialized);
    assert ((mConfigReads == 1) && (mDiagnosticWrites == 1));
  }

  HV_HYPERVISOR_ISOLATION_CONFIGURATION  Configuration;
  HV_HYPERVISOR_ISOLATION_CONFIGURATION  Before;

  for (UINT32 Isolation = HV_PARTITION_ISOLATION_TYPE_NONE; Isolation <= HV_PARTITION_ISOLATION_TYPE_TDX; Isolation++) {
    Reset (TRUE);
    mIsolationPrivilege                             = TRUE;
    mIsolationConfiguration.IsolationType           = Isolation;
    mIsolationConfiguration.ParavisorPresent        = 1;
    mIsolationConfiguration.SharedGpaBoundaryActive = 1;
    mIsolationConfiguration.SharedGpaBoundaryBits   = 47;
    assert (MsGetIsolationConfiguration (&Configuration) == RETURN_SUCCESS);
    assert (memcmp (&Configuration, &mIsolationConfiguration, sizeof (Configuration)) == 0);
  }

  for (UINTN Microsoft = 0; Microsoft < 2; Microsoft++) {
    Reset ((BOOLEAN)Microsoft);
    mMicrosoftInterface = FALSE;
    memset (&Configuration, 0xa5, sizeof (Configuration));
    assert (MsGetIsolationConfiguration (&Configuration) == RETURN_SUCCESS);
    HV_HYPERVISOR_ISOLATION_CONFIGURATION  Empty = { 0 };
    assert (memcmp (&Configuration, &Empty, sizeof (Configuration)) == 0);
  }

  for (UINT32 Isolation = HV_PARTITION_ISOLATION_TYPE_TDX + 1; Isolation < 16; Isolation++) {
    Reset (TRUE);
    mIsolationPrivilege                   = TRUE;
    mIsolationConfiguration.IsolationType = Isolation;
    memset (&Configuration, 0xa5, sizeof (Configuration));
    Before = Configuration;
    assert (MsGetIsolationConfiguration (&Configuration) == RETURN_UNSUPPORTED);
    assert (memcmp (&Configuration, &Before, sizeof (Configuration)) == 0);
    if (setjmp (mFailure) == 0) {
      InitializePlatformTimerFromCpuid ();
      assert (0);
    }

    assert (!mInitialized);
    assert ((mConfigReads == 0) && (mDiagnosticWrites == 1));

    Reset (FALSE);
    if (setjmp (mFailure) == 0) {
      InitializePlatformTimer (Isolation);
      assert (0);
    }

    assert (!mInitialized);
    assert ((mCpuidReads == 0) && (mConfigReads == 0) && (mDiagnosticWrites == 1));
  }

  Reset (FALSE);
  if (setjmp (mFailure) == 0) {
    GetPlatformTimerInformation ();
    assert (0);
  }

  assert ((mConfigReads == 0) && (mCpuidReads == 0) && (mDiagnosticWrites == 1));
  Reset (FALSE);
  InitializePlatformTimer (HV_PARTITION_ISOLATION_TYPE_NONE);
  assert ((mConfigReads == 1) && (mCpuidReads == 0));
  assert (GetPlatformTimerInformation () != NULL);
  assert (mConfigReads == 1);
  InitializePlatformTimerFromCpuid ();
  assert ((mConfigReads == 1) && (mCpuidReads == 0));
  puts ("Explicit timer initialization tests passed");
  return 0;
}
