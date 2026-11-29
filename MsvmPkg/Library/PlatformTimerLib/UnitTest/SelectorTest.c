/** @file
  Host-only tests of early platform selection and timer-free failure reporting.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "../PlatformTimerLib.c"

STATIC struct {
  UEFI_CONFIG_STRUCTURE_COUNT          Count;
  UEFI_CONFIG_PLATFORM_INFORMATION     Platform;
  UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
} mBlob;
STATIC BOOLEAN  mHypervisorPresent;
STATIC BOOLEAN  mMicrosoftInterface;
STATIC BOOLEAN  mIsolationPrivilege;
STATIC UINT32   mIsolationType;
STATIC UINTN    mConfigReads;
STATIC UINTN    mDiagnosticWrites;
STATIC jmp_buf  mFailure;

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
      Result.MsHvIsolationConfiguration.IsolationType = mIsolationType;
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

UINT64
EFIAPI
GetPlatformConfigBlobAddress (
  VOID
  )
{
  mConfigReads++;
  return (UINTN)&mBlob;
}

BOOLEAN
EFIAPI
SaveAndDisableInterrupts (
  VOID
  )
{
  return TRUE;
}

BOOLEAN
EFIAPI
SetInterruptState (
  IN BOOLEAN  State
  )
{
  assert (State);
  return State;
}

UINT32
EFIAPI
IoWrite32 (
  IN UINTN   Port,
  IN UINT32  Value
  )
{
  assert (Port == FixedPcdGet32 (PcdBiosBaseAddress) + mDiagnosticWrites * 4);
  if (mDiagnosticWrites == 0) {
    assert (Value == BiosDebugOutputString);
  }

  mDiagnosticWrites++;
  return Value;
}

VOID
EFIAPI
CpuDeadLoop (
  VOID
  )
{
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
  mBlob.Platform.Header.Type      = UefiConfigPlatformInformation;
  mBlob.Platform.Header.Length    = sizeof (mBlob.Platform);
  mBlob.Timer.Header.Type         = UefiConfigX64TimerInformation;
  mBlob.Timer.Header.Length       = sizeof (mBlob.Timer);
  mBlob.Timer.TscFrequency        = 1000000000;
  mBlob.Timer.ApicFrequency       = 100000000;
  mHypervisorPresent              = HypervisorPresent;
  mMicrosoftInterface             = HypervisorPresent;
  mIsolationPrivilege             = FALSE;
  mIsolationType                  = HV_PARTITION_ISOLATION_TYPE_NONE;
  mConfigReads                    = 0;
  mDiagnosticWrites               = 0;
  mInitialized                    = FALSE;
  mGeneric                        = FALSE;
}

int
main (
  void
  )
{
  UINT32  Frequency;

  for (UINTN Hypervisor = 0; Hypervisor < 2; Hypervisor++) {
    Reset ((BOOLEAN)Hypervisor);
    assert (!IsPlatformHyperVEnabled ());
    assert (GetPlatformLocalApicTimerFrequency (&Frequency) == EFI_SUCCESS);
    assert (Frequency == 100000000);
    mBlob.Timer.TscFrequency = 2000000000;
    assert (GetPlatformTimerInformation ()->TscFrequency == 1000000000);
    assert ((mConfigReads == 1) && (mDiagnosticWrites == 0));

    Reset ((BOOLEAN)Hypervisor);
    mBlob.Platform.HvEnabled = 1;
    assert (IsPlatformHyperVEnabled ());
    assert (GetPlatformLocalApicTimerFrequency (&Frequency) == EFI_UNSUPPORTED);
    assert (mConfigReads == 1);

    Reset ((BOOLEAN)Hypervisor);
    mBlob.Count.TotalStructureCount = 1;
    mBlob.Count.TotalConfigBlobSize = sizeof (mBlob.Count);
    assert (IsPlatformHyperVEnabled ());
    assert (mConfigReads == 1);
  }

  for (UINT32 Isolation = HV_PARTITION_ISOLATION_TYPE_VBS; Isolation <= HV_PARTITION_ISOLATION_TYPE_TDX; Isolation++) {
    Reset (TRUE);
    mIsolationPrivilege       = TRUE;
    mIsolationType            = Isolation;
    mBlob.Count.Header.Length = 0;
    assert (IsPlatformHyperVEnabled ());
    assert ((mConfigReads == 0) && (mDiagnosticWrites == 0));
  }

  Reset (TRUE);
  mIsolationPrivilege = TRUE;
  assert (!IsPlatformHyperVEnabled ());
  assert (mConfigReads == 1);

  for (UINTN MissingTimer = 0; MissingTimer < 2; MissingTimer++) {
    Reset (FALSE);
    if (MissingTimer) {
      mBlob.Count.TotalStructureCount = 2;
      mBlob.Count.TotalConfigBlobSize = sizeof (mBlob.Count) + sizeof (mBlob.Platform);
    } else {
      mBlob.Platform.Reserved = 1;
    }

    if (setjmp (mFailure) == 0) {
      GetPlatformTimerInformation ();
      assert (0);
    }

    assert (!mInitialized);
    assert ((mConfigReads == 1) && (mDiagnosticWrites == 2));
  }

  puts ("Early platform selection tests passed");
  return 0;
}
