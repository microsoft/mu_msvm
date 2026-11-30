/** @file
  Shared record framing and early platform policy, independent of PEI services.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Library/PlatformConfigLib.h>

EFI_STATUS
EFIAPI
InitializePlatformConfigIterator (
  IN CONST VOID                 *ConfigBlob,
  IN UINTN                      AvailableSize,
  OUT PLATFORM_CONFIG_ITERATOR  *Iterator
  )
{
  CONST UEFI_CONFIG_STRUCTURE_COUNT  *Count = ConfigBlob;

  if ((ConfigBlob == NULL) || (AvailableSize < sizeof (*Count))) {
    return EFI_INVALID_PARAMETER;
  }

  if ((Count->Header.Type != UefiConfigStructureCount) ||
      (Count->Header.Length != sizeof (*Count)) ||
      (Count->TotalStructureCount < 1) ||
      (Count->TotalConfigBlobSize < sizeof (*Count)) ||
      (Count->TotalConfigBlobSize > AvailableSize) ||
      (Count->TotalStructureCount - 1 >
       (Count->TotalConfigBlobSize - sizeof (*Count)) / sizeof (UEFI_CONFIG_HEADER)))
  {
    return EFI_INVALID_PARAMETER;
  }

  PLATFORM_CONFIG_ITERATOR  Initial = { Count, sizeof (*Count), 1, FALSE, FALSE };

  *Iterator = Initial;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
NextPlatformConfigRecord (
  IN OUT PLATFORM_CONFIG_ITERATOR  *Iterator,
  OUT CONST UEFI_CONFIG_HEADER     **Header
  )
{
  CONST UEFI_CONFIG_HEADER  *Record;

  if (Iterator->Index == Iterator->Count->TotalStructureCount) {
    return Iterator->Offset == Iterator->Count->TotalConfigBlobSize ? EFI_NOT_FOUND : EFI_INVALID_PARAMETER;
  }

  if (Iterator->Count->TotalConfigBlobSize - Iterator->Offset < sizeof (*Record)) {
    return EFI_INVALID_PARAMETER;
  }

  Record = (CONST VOID *)((CONST UINT8 *)Iterator->Count + Iterator->Offset);
  if ((Record->Length < sizeof (*Record)) || ((Record->Length % 8) != 0) ||
      (Record->Length > Iterator->Count->TotalConfigBlobSize - Iterator->Offset) ||
      (Record->Type == UefiConfigStructureCount))
  {
    return EFI_INVALID_PARAMETER;
  }

  if (Record->Type == UefiConfigFlags) {
    if (Iterator->FlagsSeen || (Record->Length != sizeof (UEFI_CONFIG_FLAGS))) {
      return EFI_INVALID_PARAMETER;
    }

    Iterator->FlagsSeen = TRUE;
  } else if (Record->Type == UefiConfigX64TimerInformation) {
    if (Iterator->TimerSeen || (Record->Length != sizeof (UEFI_CONFIG_X64_TIMER_INFORMATION))) {
      return EFI_INVALID_PARAMETER;
    }

    Iterator->TimerSeen = TRUE;
  }

  Iterator->Offset += Record->Length;
  Iterator->Index++;
  *Header = Record;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
ParsePlatformConfiguration (
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  IN BOOLEAN                             X64,
  IN BOOLEAN                             LegacyHvEnabled,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information OPTIONAL
  )
{
  UEFI_CONFIG_X64_TIMER_INFORMATION  Timer   = { 0 };
  BOOLEAN                            Enabled = LegacyHvEnabled;
  PLATFORM_CONFIG_ITERATOR           Iterator;
  CONST UEFI_CONFIG_HEADER           *Header;
  EFI_STATUS                         Status;

  Status = InitializePlatformConfigIterator (ConfigBlob, AvailableSize, &Iterator);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  while ((Status = NextPlatformConfigRecord (&Iterator, &Header)) == EFI_SUCCESS) {
    if (Header->Type == UefiConfigFlags) {
      Enabled = LegacyHvEnabled && !((CONST UEFI_CONFIG_FLAGS *)Header)->Flags.HvDisabled;
    } else if (Header->Type == UefiConfigX64TimerInformation) {
      if (!X64) {
        return EFI_INVALID_PARAMETER;
      }

      Timer = *(CONST UEFI_CONFIG_X64_TIMER_INFORMATION *)Header;
      if ((Timer.Reserved != 0) || (Timer.TscFrequency < 10000000) ||
          ((Timer.TscFrequency % 10000000) != 0) || (Timer.ApicFrequency == 0))
      {
        return EFI_INVALID_PARAMETER;
      }
    }
  }

  if (Status != EFI_NOT_FOUND) {
    return Status;
  }

  if (X64 && !Enabled && !Iterator.TimerSeen) {
    return EFI_NOT_FOUND;
  }

  if (Information != NULL) {
    *Information = Timer;
  }

  *HvEnabled = Enabled;
  return EFI_SUCCESS;
}
