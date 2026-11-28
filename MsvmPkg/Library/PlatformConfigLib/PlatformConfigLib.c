/** @file
  Locate the immutable loader configuration before PEI services are available.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Library/PcdLib.h>
#include <Library/PlatformConfigLib.h>
#include <UefiConstants.h>

UINT64
EFIAPI
GetPlatformConfigBlobAddress (
  VOID
  )
{
 #if defined (MDE_CPU_X64)
  return FixedPcdGet64 (PcdFdBaseAddress) +
         FixedPcdGet32 (PcdFdSize) +
         SIZE_4KB * MISC_PAGE_COUNT_TOTAL;
 #elif defined (MDE_CPU_AARCH64)
  return FixedPcdGet64 (PcdSystemMemoryBaseAddress);
 #else
  #error unsupported architecture
 #endif
}
