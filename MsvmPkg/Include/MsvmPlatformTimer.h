/** @file
  MSVM loader-supplied X64 timer configuration available before PEI services.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>
#include <BiosInterface.h>

/**
  Validate ordinary X64 platform and timer configuration without services.

  A clear or absent HvDisabled flag selects Hyper-V. Disabling Hyper-V requires valid
  timer information. Records may appear in any order; duplicates and malformed
  records are rejected. Both outputs are updated only on success. Information
  is zeroed when no timer record is present.
**/
EFI_STATUS
EFIAPI
ParsePlatformConfiguration (
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  );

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
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information
  );

// NULL selects Hyper-V. CVMs retain their existing configuration path;
// ordinary X64 uses the loader HvDisabled flag, defaulting to Hyper-V.
CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  );

BOOLEAN
EFIAPI
IsPlatformHyperVEnabled (
  VOID
  );
