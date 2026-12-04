// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: BSD-2-Clause-Patent

#ifdef MDE_CPU_X64
#include <Base.h>
#include <Library/BaseLib.h>
#include "MsCpuid.h"
#include <IsolationTypes.h>
#include "StaticAssert1.h"

void
MsCpuid (
  unsigned  info[4],
  int       type
  )
{
  AsmCpuid (type, /*Eax*/ &info[0], /*Ebx*/ &info[1], /*Ecx*/ &info[2], /*Edx*/ &info[3]);
}

STATIC_ASSERT_1 (HV_PARTITION_ISOLATION_TYPE_NONE == UefiIsolationTypeNone);
STATIC_ASSERT_1 (HV_PARTITION_ISOLATION_TYPE_VBS == UefiIsolationTypeVbs);
STATIC_ASSERT_1 (HV_PARTITION_ISOLATION_TYPE_SNP == UefiIsolationTypeSnp);
STATIC_ASSERT_1 (HV_PARTITION_ISOLATION_TYPE_TDX == UefiIsolationTypeTdx);

RETURN_STATUS
MsGetIsolationConfiguration (
  OUT HV_HYPERVISOR_ISOLATION_CONFIGURATION  *Configuration
  )
{
  HV_CPUID_RESULT                        Result;
  HV_HYPERVISOR_ISOLATION_CONFIGURATION  Isolation = { 0 };

  MsCpuid (Result.AsUINT32, HvCpuIdFunctionVersionAndFeatures);
  if (Result.VersionAndFeatures.HypervisorPresent) {
    MsCpuid (Result.AsUINT32, HvCpuIdFunctionHvInterface);
    if (Result.HvInterface.Interface == HvMicrosoftHypervisorInterface) {
      MsCpuid (Result.AsUINT32, HvCpuIdFunctionMsHvFeatures);
      if (Result.MsHvFeatures.PartitionPrivileges.Isolation) {
        MsCpuid (Result.AsUINT32, HvCpuidFunctionMsHvIsolationConfiguration);
        switch (Result.MsHvIsolationConfiguration.IsolationType) {
          case HV_PARTITION_ISOLATION_TYPE_NONE:
          case HV_PARTITION_ISOLATION_TYPE_VBS:
          case HV_PARTITION_ISOLATION_TYPE_SNP:
          case HV_PARTITION_ISOLATION_TYPE_TDX:
            Isolation = Result.MsHvIsolationConfiguration;
            break;
          default:
            return RETURN_UNSUPPORTED;
        }
      }
    }
  }

  *Configuration = Isolation;
  return RETURN_SUCCESS;
}

#endif
