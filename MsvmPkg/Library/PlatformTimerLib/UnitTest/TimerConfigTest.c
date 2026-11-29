/** @file
  Host-only tests of the firmware's early loader timer parser.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <MsvmPlatformTimer.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

STATIC
void
TestPlatformConfiguration (
  void
  )
{
  struct {
    UEFI_CONFIG_STRUCTURE_COUNT          Count;
    UEFI_CONFIG_PLATFORM_INFORMATION     Platform;
    UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
  } Blob = {
    {
      { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)       }, 3,          56
    },
    {
      { UefiConfigPlatformInformation, sizeof (UEFI_CONFIG_PLATFORM_INFORMATION)  }, 0,          0
    },
    {
      { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) }, 1000000000, 100000000, 0
    }
  };
  UEFI_CONFIG_X64_TIMER_INFORMATION  Output;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Before;
  BOOLEAN                            HvEnabled;
  UINT64                             Storage[sizeof (Blob) / sizeof (UINT64)];

  struct {
    UEFI_CONFIG_STRUCTURE_COUNT         Count;
    UEFI_CONFIG_PLATFORM_INFORMATION    Platform[2];
  } Duplicate = {
    {
      { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)      }, 3, 48
    },
    {
      {
        { UefiConfigPlatformInformation, sizeof (UEFI_CONFIG_PLATFORM_INFORMATION) }, 1, 0
      },
      {
        { UefiConfigPlatformInformation, sizeof (UEFI_CONFIG_PLATFORM_INFORMATION) }, 1, 0
      }
    }
  };

  _Static_assert (sizeof (Blob.Platform) == 16, "platform wire layout");
  for (UINTN PlatformFirst = 0; PlatformFirst < 2; PlatformFirst++) {
    memcpy (Storage, &Blob.Count, sizeof (Blob.Count));
    if (PlatformFirst) {
      memcpy ((UINT8 *)Storage + 16, &Blob.Platform, sizeof (Blob.Platform));
      memcpy ((UINT8 *)Storage + 32, &Blob.Timer, sizeof (Blob.Timer));
    } else {
      memcpy ((UINT8 *)Storage + 16, &Blob.Timer, sizeof (Blob.Timer));
      memcpy ((UINT8 *)Storage + 40, &Blob.Platform, sizeof (Blob.Platform));
    }

    HvEnabled = TRUE;
    assert (ParsePlatformConfiguration (Storage, sizeof (Storage), &HvEnabled, &Output) == EFI_SUCCESS);
    assert (!HvEnabled);
    assert (memcmp (&Output, &Blob.Timer, sizeof (Output)) == 0);
  }

  Blob.Platform.HvEnabled = 1;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_SUCCESS);
  assert (HvEnabled);

  // Legacy loaders omit the platform record, even when a timer is supplied.
  Blob.Platform.Header.Type = 0xffffffff;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_SUCCESS);
  assert (HvEnabled);
  Blob.Platform.Header.Type      = UefiConfigPlatformInformation;
  Blob.Count.TotalStructureCount = 2;
  Blob.Count.TotalConfigBlobSize = 32;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_SUCCESS);
  assert (HvEnabled && (Output.Header.Type == 0));

  Blob.Count.TotalStructureCount = 1;
  Blob.Count.TotalConfigBlobSize = 16;
  HvEnabled                      = FALSE;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_SUCCESS);
  assert (HvEnabled && (Output.Header.Type == 0));
  Blob.Count.TotalStructureCount = 2;
  Blob.Count.TotalConfigBlobSize = 32;

  memset (&Output, 0xa5, sizeof (Output));
  Before                  = Output;
  HvEnabled               = FALSE;
  Blob.Platform.HvEnabled = 0;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_NOT_FOUND);
  Blob.Platform.HvEnabled = 2;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  Blob.Platform.HvEnabled = 1;
  Blob.Platform.Reserved  = 1;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  Blob.Platform.Reserved      = 0;
  Blob.Platform.Header.Length = 8;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  assert (ParsePlatformConfiguration (&Duplicate, sizeof (Duplicate), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  Duplicate.Platform[1].HvEnabled = 0;
  assert (ParsePlatformConfiguration (&Duplicate, sizeof (Duplicate), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  assert (!HvEnabled && (memcmp (&Output, &Before, sizeof (Output)) == 0));

  // An invalid timer is not ignored just because Hyper-V is enabled.
  Blob.Platform.Header.Length    = sizeof (Blob.Platform);
  Blob.Count.TotalStructureCount = 3;
  Blob.Count.TotalConfigBlobSize = sizeof (Blob);
  Blob.Timer.Reserved            = 1;
  assert (ParsePlatformConfiguration (&Blob, sizeof (Blob), &HvEnabled, &Output) == EFI_INVALID_PARAMETER);
  assert (!HvEnabled && (memcmp (&Output, &Before, sizeof (Output)) == 0));
}

STATIC
void
TestRecordOrder (
  void
  )
{
  struct {
    UEFI_CONFIG_STRUCTURE_COUNT          Count;
    UEFI_CONFIG_HEADER                   Before;
    UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
    UEFI_CONFIG_HEADER                   After;
  } Blob = {
    {
      { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)       }, 4, 56
    },
    { 0xfffffffe,                    sizeof (UEFI_CONFIG_HEADER)                },
    {
      { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) },
      2400000000ULL, 100000000, 0
    },
    { 0xffffffff,                    sizeof (UEFI_CONFIG_HEADER)                }
  };
  UEFI_CONFIG_X64_TIMER_INFORMATION  Output;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Before;
  UINT64                             Storage[sizeof (Blob) / sizeof (UINT64)];

  for (UINTN TimerIndex = 0; TimerIndex < 3; TimerIndex++) {
    UINT8  *Position = (UINT8 *)Storage + sizeof (Blob.Count);

    memcpy (Storage, &Blob.Count, sizeof (Blob.Count));
    for (UINTN Index = 0; Index < 3; Index++) {
      if (Index == TimerIndex) {
        memcpy (Position, &Blob.Timer, sizeof (Blob.Timer));
        Position += sizeof (Blob.Timer);
      } else {
        memcpy (Position, &Blob.Before, sizeof (Blob.Before));
        Position += sizeof (Blob.Before);
      }
    }

    assert (ParsePlatformTimerInformation (Storage, sizeof (Storage), &Output) == EFI_SUCCESS);
    assert (memcmp (&Output, &Blob.Timer, sizeof (Output)) == 0);
  }

  memset (&Output, 0xa5, sizeof (Output));
  Before = Output;
  for (UINT32 LengthIndex = 0; LengthIndex < 4; LengthIndex++) {
    UINT32  Lengths[] = { 0, 4, 12, MAX_UINT32 };

    Blob.Before.Length = Lengths[LengthIndex];
    assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
    assert (memcmp (&Output, &Before, sizeof (Output)) == 0);
  }

  Blob.Before.Length = sizeof (Blob.Before);
  Blob.After.Length  = 16;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  assert (memcmp (&Output, &Before, sizeof (Output)) == 0);
  Blob.After.Length              = sizeof (Blob.After);
  Blob.Count.TotalStructureCount = 3;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Count.TotalStructureCount = MAX_UINT32;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Count.TotalStructureCount = 4;
  Blob.Timer.Header.Type         = 0xfffffffd;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_NOT_FOUND);
  assert (memcmp (&Output, &Before, sizeof (Output)) == 0);
}

STATIC
void
TestDuplicateRecords (
  void
  )
{
  struct {
    UEFI_CONFIG_STRUCTURE_COUNT          Count;
    UEFI_CONFIG_X64_TIMER_INFORMATION    Timer[2];
  } Blob = {
    {
      { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)       }, 3, 64
    },
    {
      {
        { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) },
        2400000000ULL, 100000000, 0
      },
      {
        { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) },
        2400000000ULL, 100000000, 0
      }
    }
  };
  UEFI_CONFIG_X64_TIMER_INFORMATION  Output;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Before;

  memset (&Output, 0xa5, sizeof (Output));
  Before = Output;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Timer[1].TscFrequency = 3000000000ULL;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  assert (memcmp (&Output, &Before, sizeof (Output)) == 0);
}

int
main (
  void
  )
{
  struct {
    UEFI_CONFIG_STRUCTURE_COUNT          Count;
    UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
  } Blob = {
    {
      { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)       }, 2, 40
    },
    {
      { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) },
      2400000000ULL, 100000000, 0
    }
  };
  UEFI_CONFIG_X64_TIMER_INFORMATION  Output;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Before;
  UINT64                             Frequencies[] = { 0, 9999999, 10000001 };

  _Static_assert (sizeof (Blob) == 40, "early timer wire layout");
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_SUCCESS);
  assert (Output.TscFrequency == 2400000000ULL);
  assert (Output.ApicFrequency == 100000000);
  Blob.Timer.TscFrequency  = 3000000000ULL;
  Blob.Timer.ApicFrequency = 1000000000;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_SUCCESS);
  assert (Output.TscFrequency == 3000000000ULL);
  assert (Output.ApicFrequency == 1000000000);

  memset (&Output, 0xa5, sizeof (Output));
  Before = Output;
  for (UINTN Size = 0; Size < sizeof (Blob); Size++) {
    assert (ParsePlatformTimerInformation (&Blob, Size, &Output) == EFI_INVALID_PARAMETER);
    assert (memcmp (&Output, &Before, sizeof (Output)) == 0);
  }

  Blob.Count.Header.Length = 8;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Count.Header.Length       = 16;
  Blob.Count.TotalConfigBlobSize = 39;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Count.TotalConfigBlobSize = 40;
  Blob.Count.TotalStructureCount = 1;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Count.TotalStructureCount = 2;
  Blob.Timer.Header.Type         = UefiConfigBiosInformation;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_NOT_FOUND);
  Blob.Timer.Header.Type   = UefiConfigX64TimerInformation;
  Blob.Timer.Header.Length = 32;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Timer.Header.Length = 24;
  Blob.Timer.Reserved      = 1;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Timer.Reserved      = 0;
  Blob.Timer.ApicFrequency = 0;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  Blob.Timer.ApicFrequency = 1;
  for (UINTN Index = 0; Index < sizeof (Frequencies) / sizeof (Frequencies[0]); Index++) {
    Blob.Timer.TscFrequency = Frequencies[Index];
    assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  }

  assert (memcmp (&Output, &Before, sizeof (Output)) == 0);

  Blob.Timer.TscFrequency = 10000000;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_SUCCESS);
  Blob.Count.TotalConfigBlobSize = 4096;
  assert (ParsePlatformTimerInformation (&Blob, sizeof (Blob), &Output) == EFI_INVALID_PARAMETER);
  TestRecordOrder ();
  TestDuplicateRecords ();
  TestPlatformConfiguration ();
  puts ("Early timer configuration tests passed");
  return 0;
}
