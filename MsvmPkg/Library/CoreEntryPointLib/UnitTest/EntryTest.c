/** @file
  Verify that core entry initializes the clock before core code can log.

  Copyright (c) Microsoft Corporation.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>

#if defined (TEST_PEI)
  #include "../Pei.c"
#else
  #include "../Dxe.c"
#endif

STATIC BOOLEAN  mClockReady;
STATIC jmp_buf  mEntered;
STATIC UINTN    mContext;

VOID
EFIAPI
InitializePlatformTimerFromCpuid (
  VOID
  )
{
  assert (!mClockReady);
  mClockReady = TRUE;
}

VOID
EFIAPI
PlatformConfigFailFast (
  VOID
  )
{
  assert (0);
}

VOID
EFIAPI
ProcessModuleEntryPointList (
#if defined (TEST_PEI)
  IN CONST EFI_SEC_PEI_HAND_OFF    *SecCoreData,
  IN CONST EFI_PEI_PPI_DESCRIPTOR  *PpiList,
  IN VOID *Context
#else
  IN VOID  *HobStart
#endif
  )
{
  assert (mClockReady);
 #if defined (TEST_PEI)
  assert ((UINTN)SecCoreData == (UINTN)&mContext);
  assert ((UINTN)PpiList == (UINTN)&mContext);
  assert (Context == NULL);
 #else
  assert (HobStart == &mContext);
  assert (gHobList == HobStart);
 #endif
  longjmp (mEntered, 1);
}

int
main (
  void
  )
{
  for (UINTN Alias = 0; Alias < 2; Alias++) {
    mClockReady = FALSE;
    if (setjmp (mEntered) == 0) {
 #if defined (TEST_PEI)
      if (Alias) {
        EfiMain ((CONST VOID *)&mContext, (CONST VOID *)&mContext);
      } else {
        _ModuleEntryPoint ((CONST VOID *)&mContext, (CONST VOID *)&mContext);
      }

 #else
      if (Alias) {
        EfiMain (&mContext);
      } else {
        _ModuleEntryPoint (&mContext);
      }

 #endif
      assert (0);
    }

    assert (mClockReady);
  }

  puts ("Core entry clock-order test passed");
  return 0;
}
