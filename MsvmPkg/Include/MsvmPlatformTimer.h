/** @file
  X64 timer configuration established before any counter reads.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>
#include <BiosInterface.h>

// SEC calls this before logging, using its existing isolation handoff.
// Other modules initialize through the library constructor.
VOID
EFIAPI
InitializePlatformTimer (
  IN UINT32  IsolationType
  );

VOID
EFIAPI
InitializePlatformTimerFromCpuid (
  VOID
  );

CONST UEFI_CONFIG_X64_TIMER_INFORMATION *
EFIAPI
GetPlatformTimerInformation (
  VOID
  );
