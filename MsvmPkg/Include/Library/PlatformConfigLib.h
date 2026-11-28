/** @file
  Phase-independent access to the loader's configuration blob.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Base.h>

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
