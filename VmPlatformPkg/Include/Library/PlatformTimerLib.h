/** @file
  Platform clock input for the generic local APIC timer driver.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>

/**
  Return the undivided local APIC timer frequency in Hz.

  @param[out] Frequency  Set only on success.

  @retval EFI_SUCCESS      The platform uses the local APIC timer.
  @retval EFI_UNSUPPORTED  The platform uses another timer driver.
**/
EFI_STATUS
EFIAPI
GetPlatformLocalApicTimerFrequency (
  OUT UINT32  *Frequency
  );
