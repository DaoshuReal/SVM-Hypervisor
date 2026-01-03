# AMD SVM Hypervisor (Educational / Experimental)

This repository contains a personal **Type-2 AMD SVM-based hypervisor** implemented as a Windows kernel driver.

This is not a framework, not production-ready software, and not intended for real-world deployment.
Some parts of the implementation intentionally favor simplicity or experimentation over correctness or elegance.

---

## Overview

The hypervisor:
- Uses **AMD Secure Virtual Machine (SVM)** extensions
- Virtualizes all logical processors
- Sets up **Nested Paging (NPT)** with an identity-mapped layout
- Handles a minimal set of **VMEXITs**
- Exposes a small **VMCALL-based interface** to usermode
- Implements a self-hiding mechanism using NPT remapping

The code is written to be readable and traceable rather than optimal.

---

## Key Components

### Driver Entry
The driver performs a minimal startup sequence:
1. Verifies SVM support on the current machine
2. Preallocates paging-related memory used later for NPT manipulation
3. Spawns a system thread to virtualize all processors

Virtualization is deferred to a separate thread to avoid blocking driver initialization.

---

### Processor Virtualization

Each processor is virtualized by:
- Capturing the current execution context
- Enabling `EFER.SVME`
- Initializing guest and host VMCBs
- Executing `VMRUN`

A shared data structure is used to coordinate setup across all processors and to signal when virtualization
has completed system-wide.

---

### Nested Paging (NPT)

The initial NPT layout is a simple **identity map** using 1GB pages.
This makes early bring-up straightforward and avoids unnecessary complexity during setup.

Later, smaller paging structures (2MB and 4KB) are introduced selectively when memory needs to be manipulated.

---

### VMEXIT Handling

The hypervisor handles a limited set of exits:
- `VMMCALL` for hypervisor communication
- `RDMSR / WRMSR` with basic validation

Unrecognized exits are ignored and execution resumes normally.

VMEXIT handling is intentionally minimal to keep the control flow easy to follow.

---

### VMCALL Interface

A simple VMCALL interface is exposed to usermode.
Calls are validated using a hard coded communication key.

Supported commands:
- **Ping**: check whether the hypervisor is present
- **ProtectHypervisor**: trigger the self-hiding logic
- **FlushTlb**: force a TLB invalidation after NPT changes

Invalid calls result in a general protection exception being injected into the guest.

---

## Self-Hiding Mechanism

The hypervisor attempts to hide its own memory using NPT manipulation.

At a high level:
1. The driver scans backward in memory to locate its own PE headers
2. The physical address range of the image is determined
3. New paging structures are constructed for the affected regions
4. Pages belonging to the hypervisor image are remapped to a single blank physical page

This is done after virtualization is active, so only guest-visible mappings are affected.

This approach is deliberately pragmatic rather than robust.
It exists primarily as an experiment in NPT control and memory translation behavior.

---

## Usermode Component

A small usermode application is included to:
- Check for hypervisor presence
- Request hypervisor self-hiding
- Flush the TLB

Communication is performed entirely through VMCALLs.

---

## Demonstration

The image below shows the result of the hypervisor's self-hiding logic in action, where the hypervisor's
memory is no longer visible from the guest's perspective after NPT remapping.

![Hidden hypervisor memory](images/hidden.png)


---

## Limitations and Notes

- Educational project only
- Not hardened against detection
- Not designed for anti-cheat evasion and is most likely detected
- Makes several assumptions about system state
- **Page splitting is experimental and partially unreliable**  
  In some cases, pages that are split from large NPT mappings (1GB → 2MB → 4KB) may fail to hide correctly or remain visible to the guest.  
  I believe this is likely related to incomplete or incorrect TLB flushing after NPT updates, particularly across processors.  
  This is a known limitation of the current implementation that can be fixed relatively easily.

Some implementation choices are intentionally simple or unconventional in order to keep the project approachable.

---

## What This Project Is For

- Learning AMD SVM
- Understanding VMCB setup and lifecycle
- Experimenting with Nested Paging
- Exploring VMEXIT handling on Windows
- Gaining practical experience with kernel-level virtualization

If something looks unusual, it is likely the result of experimentation rather than oversight.

---

## Requirements

- AMD CPU with SVM support
- SVM enabled in BIOS
- Windows x64

---
