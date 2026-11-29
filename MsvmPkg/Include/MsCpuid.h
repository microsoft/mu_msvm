// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#ifdef MDE_CPU_X64
  #include <Base.h>
  #include <Hv/HvGuestCpuid.h>

void
MsCpuid (
  unsigned  CPUInfo[4],
  int       InfoType
  );

// PCD- and timer-independent detection. Unknown isolation types fail without
// updating Configuration; absent isolation publishes an empty configuration.
RETURN_STATUS
MsGetIsolationConfiguration (
  OUT HV_HYPERVISOR_ISOLATION_CONFIGURATION  *Configuration
  );

#endif
