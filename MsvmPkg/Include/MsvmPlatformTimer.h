/** @file
  MSVM loader-supplied X64 timer configuration available before PEI services.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>
#include <BiosInterface.h>

/**
  Find one timer record anywhere in a bounded configuration blob.

  Validates record framing, count, lengths and clock values without PEI
  services. Unknown records are skipped. Duplicate timer records are rejected.
  Information is updated only on success.

  @param[in]  ConfigBlob     Readable blob beginning with StructureCount.
  @param[in]  AvailableSize  Number of readable bytes supplied by the caller.
  @param[out] Information    Validated timer information.
**/
EFI_STATUS
EFIAPI
ParsePlatformTimerInformation (
  IN CONST VOID                         *ConfigBlob,
  IN UINTN                              AvailableSize,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  );

// NULL selects the normal Hyper-V profile. Unenlightened X64 requires
// a valid loader record; missing or malformed input fails explicitly.
CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  );
