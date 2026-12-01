# Security Policy

## Supported Versions

Only the latest commit on the default branch receives security fixes.

## Reporting a Vulnerability

Please report vulnerabilities privately through GitHub:
**Security tab, then "Report a vulnerability"** on this repository
(https://github.com/AyhamJo7/MicroL4/security/advisories/new).

**Please do not open a public issue or pull request that describes the vulnerability.**
If private reporting is unavailable, open an issue that only asks for a private contact channel and
contains no technical details.

Please include:

* A description of the vulnerability and its impact
* Steps to reproduce, or a proof of concept
* The affected commit or version
* A suggested fix, if you have one

You can expect an acknowledgement within a few days. If the issue is confirmed, a fix is released
and the report is credited unless you prefer to stay anonymous.

## Scope

MicroL4 is a minimal L4-style x86-64 microkernel. Memory-safety bugs, privilege-boundary
bypasses and IPC validation flaws are in scope. It is not hardened for production use.

## Security Best Practices

When using MicroL4:

* Run it in an emulator or a disposable virtual machine, not on hardware you care about
* Build with the toolchain image in `toolchain/` so builds are reproducible
