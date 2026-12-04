/** @file
  Establish the X64 clock before PEI core's pre-constructor diagnostics.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <PiPei.h>
#include <Library/PeiCoreEntryPoint.h>
#include <Library/PlatformConfigLib.h>
#include <MsvmPlatformTimer.h>

VOID
EFIAPI
_ModuleEntryPoint (
  IN CONST EFI_SEC_PEI_HAND_OFF    *SecCoreData,
  IN CONST EFI_PEI_PPI_DESCRIPTOR  *PpiList
  )
{
  InitializePlatformTimerFromCpuid ();
  ProcessModuleEntryPointList (SecCoreData, PpiList, NULL);
  PlatformConfigFailFast ();
}

VOID
EFIAPI
EfiMain (
  IN CONST EFI_SEC_PEI_HAND_OFF    *SecCoreData,
  IN CONST EFI_PEI_PPI_DESCRIPTOR  *PpiList
  )
{
  _ModuleEntryPoint (SecCoreData, PpiList);
}
