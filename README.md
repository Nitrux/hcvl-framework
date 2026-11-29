# Hardware Compatibility Validation Layer (HCVL) | [![License](https://img.shields.io/badge/License-BSD_3--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause)

A framework that ensures that Nitrux runs in a predictable, supportable, and well-understood environment. It reduces ambiguity by validating three key areas:

- GPU and ISO alignment:
    - HCVL verifies that the hardware graphics stack matches the ISO variant (Mesa or NVIDIA).
      - If it detects a mismatch, HCVL informs the user early before the graphical session starts. Early notification avoids confusing failures and improves support clarity.
- Environment and resource awareness:
    - HCVL detects virtualized environments and low-resource systems and clearly communicates compatibility requirements. 
      - Clear communication ensures that feedback, diagnostics, and performance impressions reflect the environment Nitrux targets.
- Workflow clarity and system-model consistency:
    - HCVL intercepts unsupported host-level workflows (such as legacy package managers or unmanaged binaries) and explains alternatives
      - Interception prevents accidental misuse and helps maintain the integrity and reliability of the system.

### Runtime Requirements

```
mauikit (>= 4.0.5)
qt6 (>= 6.9.2)
qt6-wayland (>= 6.9.2)
wayland
```

# Licensing

The license for this repository and its contents is **BSD-3-Clause**.

# Issues

If you find problems with the contents of this repository, please create an issue and use the **🐞 Bug report** template.

## Submitting a bug report

Before submitting a bug, you should look at the [existing bug reports](https://github.com/Nitrux/hcvl-framework/issues) to verify that no one has reported the bug already.

©2026 Nitrux Latinoamericana S.C.
