/** @file
  Find and validate timer configuration without PEI services.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <MsvmPlatformTimer.h>

STATIC
EFI_STATUS
FindPlatformInformation (
  IN CONST UEFI_CONFIG_STRUCTURE_COUNT         *Count,
  OUT CONST UEFI_CONFIG_PLATFORM_INFORMATION   **PlatformInformation,
  OUT CONST UEFI_CONFIG_X64_TIMER_INFORMATION  **Information
  )
{
  CONST UEFI_CONFIG_HEADER                 *Header;
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Timer    = NULL;
  CONST UEFI_CONFIG_PLATFORM_INFORMATION   *Platform = NULL;
  UINTN                                    Offset    = sizeof (*Count);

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

    if (Header->Type == UefiConfigStructureCount) {
      return EFI_INVALID_PARAMETER;
    } else if (Header->Type == UefiConfigPlatformInformation) {
      if ((Platform != NULL) || (Header->Length != sizeof (*Platform))) {
        return EFI_INVALID_PARAMETER;
      }

      Platform = (CONST VOID *)Header;
    } else if (Header->Type == UefiConfigX64TimerInformation) {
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

  *PlatformInformation = Platform;
  *Information         = Timer;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
ParsePlatformConfiguration (
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  )
{
  CONST UEFI_CONFIG_STRUCTURE_COUNT        *Count;
  CONST UEFI_CONFIG_X64_TIMER_INFORMATION  *Timer;
  CONST UEFI_CONFIG_PLATFORM_INFORMATION   *Platform;
  UEFI_CONFIG_X64_TIMER_INFORMATION        Empty = { 0 };
  BOOLEAN                                  Enabled;
  EFI_STATUS                               Status;

  if ((ConfigBlob == NULL) || (AvailableSize < sizeof (*Count))) {
    return EFI_INVALID_PARAMETER;
  }

  Count = ConfigBlob;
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

  Status = FindPlatformInformation (Count, &Platform, &Timer);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((Platform != NULL) &&
      ((Platform->HvEnabled > 1) || (Platform->Reserved != 0)))
  {
    return EFI_INVALID_PARAMETER;
  }

  if ((Timer != NULL) &&
      ((Timer->Reserved != 0) ||
       (Timer->TscFrequency < 10000000) ||
       ((Timer->TscFrequency % 10000000) != 0) ||
       (Timer->ApicFrequency == 0)))
  {
    return EFI_INVALID_PARAMETER;
  }

  Enabled = (Platform == NULL) || (Platform->HvEnabled != 0);
  if (!Enabled && (Timer == NULL)) {
    return EFI_NOT_FOUND;
  }

  *HvEnabled   = Enabled;
  *Information = (Timer != NULL) ? *Timer : Empty;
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
  UEFI_CONFIG_X64_TIMER_INFORMATION  Timer;
  BOOLEAN                            HvEnabled;
  EFI_STATUS                         Status;

  Status = ParsePlatformConfiguration (ConfigBlob, AvailableSize, &HvEnabled, &Timer);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Timer.Header.Type != UefiConfigX64TimerInformation) {
    return EFI_NOT_FOUND;
  }

  *Information = Timer;
  return EFI_SUCCESS;
}
