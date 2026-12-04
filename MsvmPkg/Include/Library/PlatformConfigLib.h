/** @file
  Phase-independent access to the loader's configuration blob.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>
#include <BiosInterface.h>

typedef struct {
  CONST UEFI_CONFIG_STRUCTURE_COUNT    *Count;
  UINTN                                Offset;
  UINT32                               Index;
  BOOLEAN                              FlagsSeen;
  BOOLEAN                              TimerSeen;
} PLATFORM_CONFIG_ITERATOR;

EFI_STATUS
EFIAPI
InitializePlatformConfigIterator (
  IN CONST VOID                 *ConfigBlob,
  IN UINTN                      AvailableSize,
  OUT PLATFORM_CONFIG_ITERATOR  *Iterator
  );

// EFI_NOT_FOUND means a completely validated end of the declared blob.
EFI_STATUS
EFIAPI
NextPlatformConfigRecord (
  IN OUT PLATFORM_CONFIG_ITERATOR  *Iterator,
  OUT CONST UEFI_CONFIG_HEADER     **Header
  );

/**
  Resolve ordinary platform policy without services, logging or global state.

  HvDisabled can only opt out: a clear or absent flag preserves LegacyHvEnabled.
  Only X64 requires supplied clocks when Hyper-V is disabled. Records can be in
  any order; outputs are published only after the whole blob is validated.
**/
EFI_STATUS
EFIAPI
ParsePlatformConfiguration (
  IN CONST VOID                          *ConfigBlob,
  IN UINTN                               AvailableSize,
  IN BOOLEAN                             X64,
  IN BOOLEAN                             LegacyHvEnabled,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information OPTIONAL
  );

EFI_STATUS
EFIAPI
ReadPlatformConfiguration (
  IN BOOLEAN                             LegacyHvEnabled,
  OUT BOOLEAN                            *HvEnabled,
  OUT UEFI_CONFIG_X64_TIMER_INFORMATION  *Information OPTIONAL
  );

// Reports through the BIOS device without timestamped logging, then halts.
VOID
EFIAPI
PlatformConfigFailFast (
  VOID
  );

/**
  Return the configuration blob address using only fixed build-time values.

  Before SEC entry, the loader must populate StructureCount and make its entire
  declared TotalConfigBlobSize readable through the initial firmware mapping.
  The blob remains immutable for the firmware's lifetime. This accessor does
  not require PEI services or dynamically initialized PCDs.

  @return The physical address, identity mapped at firmware entry.
**/
UINT64
EFIAPI
GetPlatformConfigBlobAddress (
  VOID
  );
