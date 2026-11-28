/** @file
  Find and validate timer configuration without PEI services.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <MsvmPlatformTimer.h>

STATIC
EFI_STATUS
FindTimerInformation (
  IN CONST UEFI_CONFIG_STRUCTURE_COUNT         *Count,
  OUT CONST UEFI_CONFIG_X64_TIMER_INFORMATION  **Information
  )
{
  CONST UEFI_CONFIG_HEADER                 *Header;
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Timer = NULL;
  UINTN                                    Offset = sizeof (*Count);

  for (UINT32 Index = 1; Index < Count->TotalStructureCount; Index++) {
    if (Count->TotalConfigBlobSize - Offset < sizeof (*Header)) {
      return EFI_INVALID_PARAMETER;
    }

    Header = (CONST VOID *)((CONST UINT8 *)Count + Offset);
    if ((Header->Length < sizeof (*Header)) ||
        ((Header->Length % 8) != 0) ||
        (Header->Length > Count->TotalConfigBlobSize - Offset))
    {
      return EFI_INVALID_PARAMETER;
    }

    if (Header->Type == UefiConfigX64TimerInformation) {
      if ((Timer != NULL) || (Header->Length != sizeof (*Timer))) {
        return EFI_INVALID_PARAMETER;
      }

      Timer = (CONST VOID *)Header;
    }

    Offset += Header->Length;
  }

  if (Offset != Count->TotalConfigBlobSize) {
    return EFI_INVALID_PARAMETER;
  }

  if (Timer == NULL) {
    return EFI_NOT_FOUND;
  }

  *Information = Timer;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
ParsePlatformTimerInformation (
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  )
{
  CONST UEFI_CONFIG_STRUCTURE_COUNT        *Count;
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Timer;
  EFI_STATUS                               Status;

  if (AvailableSize < sizeof (*Count)) {
    return EFI_INVALID_PARAMETER;
  }

  Count = ConfigBlob;
  if ((Count->Header.Type != UefiConfigStructureCount) ||
      (Count->Header.Length != sizeof (*Count)) ||
      (Count->TotalStructureCount < 2) ||
      (Count->TotalConfigBlobSize < sizeof (*Count)) ||
      (Count->TotalConfigBlobSize > AvailableSize) ||
      (Count->TotalStructureCount - 1 >
       (Count->TotalConfigBlobSize - sizeof (*Count)) / sizeof (UEFI_CONFIG_HEADER)))
  {
    return EFI_INVALID_PARAMETER;
  }

  Status = FindTimerInformation (Count, &Timer);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((Timer->Reserved != 0) ||
      (Timer->TscFrequency < 10000000) ||
      ((Timer->TscFrequency % 10000000) != 0) ||
      (Timer->ApicFrequency == 0))
  {
    return EFI_INVALID_PARAMETER;
  }

  *Information = *Timer;
  return EFI_SUCCESS;
}
