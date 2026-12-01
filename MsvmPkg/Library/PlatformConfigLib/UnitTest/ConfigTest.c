/** @file
  Host-only tests of common early and PEI configuration parsing.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Library/PlatformConfigLib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  UEFI_CONFIG_STRUCTURE_COUNT          Count;
  UEFI_CONFIG_FLAGS                    Flags;
  UEFI_CONFIG_X64_TIMER_INFORMATION    Timer;
  UEFI_CONFIG_HEADER                   Unknown;
} TEST_BLOB;

STATIC TEST_BLOB  mBlob = {
  {
    { UefiConfigStructureCount,      sizeof (UEFI_CONFIG_STRUCTURE_COUNT)       }, 4,          sizeof (TEST_BLOB)
  },
  {
    { UefiConfigFlags,               sizeof (UEFI_CONFIG_FLAGS)                 }, { 0 }
  },
  {
    { UefiConfigX64TimerInformation, sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION) }, 1000000000, 100000000, 0
  },
  { 0xffffffff,                    sizeof (UEFI_CONFIG_HEADER)                }
};

STATIC
EFI_STATUS
Parse (
  CONST VOID                         *Blob,
  UINTN                              Size,
  BOOLEAN                            X64,
  BOOLEAN                            LegacyHv,
  BOOLEAN                            *Hv,
  UEFI_CONFIG_X64_TIMER_INFORMATION  *Timer
  )
{
  return ParsePlatformConfiguration (Blob, Size, X64, LegacyHv, Hv, Timer);
}

STATIC
VOID
ExpectInvalid (
  TEST_BLOB  *Blob
  )
{
  BOOLEAN                            Hv = FALSE;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Timer;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Before;

  memset (&Timer, 0xa5, sizeof (Timer));
  Before = Timer;
  assert (Parse (Blob, sizeof (*Blob), TRUE, TRUE, &Hv, &Timer) == EFI_INVALID_PARAMETER);
  assert (!Hv && (memcmp (&Before, &Timer, sizeof (Timer)) == 0));
}

int
main (
  void
  )
{
  TEST_BLOB                          Blob;
  BOOLEAN                            Hv;
  UEFI_CONFIG_X64_TIMER_INFORMATION  Timer;
  PLATFORM_CONFIG_ITERATOR           Iterator;
  CONST UEFI_CONFIG_HEADER           *Record;

  // Both architectures preserve old Hyper-V loaders; ARM also preserves x2=Generic.
  for (UINTN X64 = 0; X64 < 2; X64++) {
    for (UINTN LegacyHv = 0; LegacyHv < 2; LegacyHv++) {
      for (UINTN Disabled = 0; Disabled < 2; Disabled++) {
        Blob                        = mBlob;
        Blob.Flags.Flags.HvDisabled = Disabled;
        if (!X64) {
          Blob.Timer.Header.Type = 0xfffffffe;
        }

        assert (Parse (&Blob, sizeof (Blob), X64, LegacyHv, &Hv, &Timer) == EFI_SUCCESS);
        assert (Hv == (LegacyHv && !Disabled));
        if (!X64) {
          assert (Timer.Header.Type == 0);
        }
      }
    }
  }

  Blob                                    = mBlob;
  Blob.Flags.Flags.TpmLargeBuffersEnabled = 1;
  UINT64  Bits;

  memcpy (&Bits, &Blob.Flags.Flags, sizeof (Bits));
  assert (Bits == (1ULL << 34));
  assert (Parse (&Blob, sizeof (Blob), TRUE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
  assert (Hv);
  Blob.Flags.Flags.HvDisabled = 1;
  memcpy (&Bits, &Blob.Flags.Flags, sizeof (Bits));
  assert (Bits == (3ULL << 34));
  assert (Parse (&Blob, sizeof (Blob), TRUE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
  assert (!Hv);

  Blob                        = mBlob;
  Blob.Flags.Flags.HvDisabled = 1;

  memcpy (&Bits, &Blob.Flags.Flags, sizeof (Bits));
  assert (Bits == (1ULL << 35));
  Blob.Flags.Flags.Reserved                 = 1;
  Blob.Flags.Flags.SerialControllersEnabled = 1;
  // Every ordering of flags, clocks and an unrelated record.
  CONST UINTN               Orders[][3] = {
    { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 }
  };
  CONST UEFI_CONFIG_HEADER  *Records[] = { &Blob.Flags.Header, &Blob.Timer.Header, &Blob.Unknown };

  for (UINTN Order = 0; Order < 6; Order++) {
    UINT64  Storage[sizeof (Blob) / sizeof (UINT64)];

    memcpy (Storage, &Blob.Count, sizeof (Blob.Count));
    UINTN  Offset = sizeof (Blob.Count);
    for (UINTN Index = 0; Index < 3; Index++) {
      CONST UEFI_CONFIG_HEADER  *Input = Records[Orders[Order][Index]];
      memcpy ((UINT8 *)Storage + Offset, Input, Input->Length);
      Offset += Input->Length;
    }

    assert (Parse (Storage, sizeof (Storage), TRUE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
    assert (!Hv && (Timer.TscFrequency == 1000000000));
  }

  Blob                   = mBlob;
  Blob.Flags.Header.Type = 0xfffffffe;
  assert (Parse (&Blob, sizeof (Blob), TRUE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
  assert (Hv);
  Blob                           = mBlob;
  Blob.Count.TotalStructureCount = 1;
  Blob.Count.TotalConfigBlobSize = sizeof (Blob.Count);
  assert (Parse (&Blob, sizeof (Blob), TRUE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
  assert (Hv);

  Blob                        = mBlob;
  Blob.Flags.Flags.HvDisabled = 1;
  Blob.Timer.Header.Type      = 0xfffffffe;
  assert (Parse (&Blob, sizeof (Blob), TRUE, TRUE, &Hv, &Timer) == EFI_NOT_FOUND);
  assert (Parse (&Blob, sizeof (Blob), FALSE, TRUE, &Hv, &Timer) == EFI_SUCCESS);
  assert (!Hv);
  Blob = mBlob;
  assert (Parse (&Blob, sizeof (Blob), FALSE, TRUE, &Hv, &Timer) == EFI_INVALID_PARAMETER);

  for (UINTN Size = 0; Size < sizeof (Blob); Size++) {
    Blob = mBlob;
    assert (Parse (&Blob, Size, TRUE, TRUE, &Hv, &Timer) == EFI_INVALID_PARAMETER);
  }

  for (UINTN Index = 0; Index < 5; Index++) {
    UINT32  Lengths[] = { 0, 4, 12, MAX_UINT32, MAX_UINT32 - 7 };
    Blob                = mBlob;
    Blob.Unknown.Length = Lengths[Index];
    ExpectInvalid (&Blob);
  }

  Blob                     = mBlob;
  Blob.Count.Header.Length = 8;
  ExpectInvalid (&Blob);
  Blob                           = mBlob;
  Blob.Count.TotalStructureCount = 0;
  ExpectInvalid (&Blob);
  Blob                           = mBlob;
  Blob.Count.TotalStructureCount = 3;
  ExpectInvalid (&Blob);
  Blob                           = mBlob;
  Blob.Count.TotalStructureCount = MAX_UINT32;
  ExpectInvalid (&Blob);
  Blob = mBlob;
  Blob.Count.TotalConfigBlobSize--;
  ExpectInvalid (&Blob);
  Blob              = mBlob;
  Blob.Unknown.Type = UefiConfigStructureCount;
  ExpectInvalid (&Blob);
  Blob                     = mBlob;
  Blob.Flags.Header.Length = 8;
  ExpectInvalid (&Blob);
  Blob              = mBlob;
  Blob.Unknown.Type = UefiConfigFlags;
  ExpectInvalid (&Blob);
  Blob                     = mBlob;
  Blob.Timer.Header.Length = 32;
  ExpectInvalid (&Blob);
  Blob              = mBlob;
  Blob.Unknown.Type = UefiConfigX64TimerInformation;
  ExpectInvalid (&Blob);
  Blob                = mBlob;
  Blob.Timer.Reserved = 1;
  ExpectInvalid (&Blob);
  Blob                     = mBlob;
  Blob.Timer.ApicFrequency = 0;
  ExpectInvalid (&Blob);
  Blob                    = mBlob;
  Blob.Timer.TscFrequency = 9999999;
  ExpectInvalid (&Blob);
  Blob                    = mBlob;
  Blob.Timer.TscFrequency = 10000001;
  ExpectInvalid (&Blob);

  // PEI consumes the same iterator and cannot read past the declared count/size.
  assert (InitializePlatformConfigIterator (&mBlob, sizeof (mBlob), &Iterator) == EFI_SUCCESS);
  UINTN  Seen = 0;

  while (NextPlatformConfigRecord (&Iterator, &Record) == EFI_SUCCESS) {
    Seen++;
  }

  assert (Seen == 3);
  assert (NextPlatformConfigRecord (&Iterator, &Record) == EFI_NOT_FOUND);

  struct {
    UEFI_CONFIG_STRUCTURE_COUNT    Count;
    UEFI_CONFIG_FLAGS              Flags[2];
  } DuplicateFlags = {
    {
      { UefiConfigStructureCount, sizeof (UEFI_CONFIG_STRUCTURE_COUNT) }, 3, 48
    },
    { mBlob.Flags,              mBlob.Flags                          }
  };
  struct {
    UEFI_CONFIG_STRUCTURE_COUNT          Count;
    UEFI_CONFIG_X64_TIMER_INFORMATION    Timer[2];
  } DuplicateTimers = {
    {
      { UefiConfigStructureCount, sizeof (UEFI_CONFIG_STRUCTURE_COUNT) }, 3, 64
    },
    { mBlob.Timer,              mBlob.Timer                          }
  };
  for (UINTN Different = 0; Different < 2; Different++) {
    DuplicateFlags.Flags[1].Flags.HvDisabled = Different;
    DuplicateTimers.Timer[1].TscFrequency   += Different * 10000000;
    assert (Parse (&DuplicateFlags, sizeof (DuplicateFlags), TRUE, TRUE, &Hv, &Timer) == EFI_INVALID_PARAMETER);
    assert (Parse (&DuplicateTimers, sizeof (DuplicateTimers), TRUE, TRUE, &Hv, &Timer) == EFI_INVALID_PARAMETER);
  }

  assert (ParsePlatformConfiguration (&mBlob, sizeof (mBlob), TRUE, TRUE, &Hv, NULL) == EFI_SUCCESS);
  puts ("Common platform configuration tests passed");
  return 0;
}
