# Project

This repo contains the Msvm firmware project for virtual machines running with
the Microsoft hypervisor.

This repository is built on top of Project Mu.  Please see Project Mu for details https://microsoft.github.io/mu

## Developer Guide

Start with [Building MsvmPkg](MsvmPkg/Docs/BUILDING.md) for a self-contained Windows clone-to-build workflow,
including X64 and AARCH64 release builds with Visual Studio 2022 or 2026 and an unattended development loop.
See the [developer guide](MsvmPkg/Docs/DEVGUIDE.md) for deployment, debugging, and logging.

## Firmware Artifacts

Patina and Legacy C Core CI names firmware artifacts using this case-sensitive format:

```text
firmware-<TARGET>-<ARCH>-<TOOLCHAIN>[-legacy]
```

GitHub release assets use the same name with a `.tar.gz` suffix. Consumers such as
OpenVMM should select an exact asset name from a specific release tag. For example:

```text
firmware-RELEASE-X64-CLANGPDB.tar.gz
firmware-RELEASE-X64-CLANGPDB-legacy.tar.gz
```

The Rust Patina DXE core is the default and uses the unsuffixed name. The legacy
C DXE core adds `-legacy`;
the brackets above indicate an optional suffix and are not part of the name.
`TOOLCHAIN` identifies the EDK II toolchain; the Patina core is supplied as a
prebuilt dependency. Both `DEBUG` and `RELEASE` targets are built for each of these
combinations:

| Architecture | Toolchain | DXE Core |
| --- | --- | --- |
| X64 | CLANGPDB | C, Patina |
| AARCH64 | CLANGPDB | C, Patina |

Each firmware archive contains `FV/MSVM.fd` and the `MAP/` and `PDB/` symbol
directories. CI build logs use the same variant suffix with a `logs-` prefix and
are not included in releases. Releases are published after successful main-branch
push validation, including OpenVMM boot tests of all X64 and AARCH64 variants.

Unsuffixed assets now contain Patina instead of the C core. Consumers that need
the C core must add `-legacy` to their asset selection for new releases. Consumers
using the former `-patina` suffix should switch to the unsuffixed names. Consumers
using boolean-suffixed names must also update their selection for new releases.
Existing release assets retain their names. Archive contents are unchanged.

## Runtime CI

OpenVMM boots Ubuntu with every DEBUG/RELEASE C-core and Patina firmware variant.
X64 runs on `ubuntu-24.04` with KVM and the Ubuntu 25.04 X64 image. AARCH64 uses
the Ubuntu 24.04 ARM64 image and a self-hosted runner labeled `self-hosted`,
`Windows`, and `ARM64`, with Windows Hypervisor Platform enabled and a running
hypervisor. Provision this runner before enabling the workflow in a repository;
without it, the ARM64 job will queue and releases will wait for that job.

The Windows runner needs PowerShell 7, Git Bash (including GNU utilities),
GitHub CLI, jq, curl, and tar on PATH. Its service account must be able to query
Windows optional features. Prefer a dedicated ephemeral runner, restricted to
this repository. Fork pull requests do not run on the self-hosted runner;
same-repository pull requests, main pushes, and manual runs include ARM64 tests.

Each architecture downloads matching OpenVMM binaries and test metadata from a
successful upstream run. Missing artifacts or an empty test selection fail the
job. Results are uploaded separately per architecture and firmware variant.
These are boot smoke tests, not an Arm ACS or V-BSA compliance acceptance suite.

## Contributing

This project welcomes [contributions](MsvmPkg/Docs/CONTRIBUTING.md) and suggestions.  Most contributions require you to agree to a
Contributor License Agreement (CLA) declaring that you have the right to, and actually do, grant us
the rights to use your contribution. For details, visit [Contributor License Agreements](https://cla.opensource.microsoft.com).

When you submit a pull request, a CLA bot will automatically determine whether you need to provide
a CLA and decorate the PR appropriately (e.g., status check, comment). Simply follow the instructions
provided by the bot. You will only need to do this once across all repos using our CLA.

This project has adopted the [Microsoft Open Source Code of Conduct](https://opensource.microsoft.com/codeofconduct/).
For more information see the [Code of Conduct FAQ](https://opensource.microsoft.com/codeofconduct/faq/) or
contact [opencode@microsoft.com](mailto:opencode@microsoft.com) with any additional questions or comments.

## Trademarks

This project may contain trademarks or logos for projects, products, or services. Authorized use of Microsoft
trademarks or logos is subject to and must follow
[Microsoft's Trademark & Brand Guidelines](https://www.microsoft.com/legal/intellectualproperty/trademarks/usage/general).
Use of Microsoft trademarks or logos in modified versions of this project must not cause confusion or imply Microsoft sponsorship.
Any use of third-party trademarks or logos are subject to those third-party's policies.

