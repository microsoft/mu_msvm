/** @file
  Establish the X64 clock before DXE core's pre-constructor diagnostics.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <PiDxe.h>
#include <Library/DxeCoreEntryPoint.h>
#include <Library/PlatformConfigLib.h>
#include <MsvmPlatformTimer.h>

VOID  *gHobList = NULL;

VOID
EFIAPI
_ModuleEntryPoint (
  IN VOID  *HobStart
  )
{
  gHobList = HobStart;
  InitializePlatformTimerFromCpuid ();
  ProcessModuleEntryPointList (HobStart);
  PlatformConfigFailFast ();
}

VOID
EFIAPI
EfiMain (
  IN VOID  *HobStart
  )
{
  _ModuleEntryPoint (HobStart);
}
