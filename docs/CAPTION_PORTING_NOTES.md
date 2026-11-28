# Reverse-engineering notes — original Biniku d3d9.dll

Repository: https://github.com/yountl/biniku

Original DLL Git blob SHA: `177b787d1dc98c519232814f10144ddc40749846`
Original DLL size: 11,776 bytes
PE machine: `0x014C` (x86)
ImageBase: `0x10000000`

## Relevant imports

- `GetSystemDirectoryW`, `lstrcatW`, `LoadLibraryW`, `GetProcAddress`
- `VirtualProtectEx`, `GetCurrentProcess`, `WriteProcessMemory`
- `MessageBoxW`

## Findings from disassembly

The proxy exposes the normal 17 D3D9 exports. Its process-attach routine invokes the real-D3D9 loader and then applies four patches to `GetModuleHandleW(nullptr) + RVA`. For each patch it temporarily changes page protection to `PAGE_EXECUTE_READWRITE` (`0x40`), writes the new buffer, and checks the results.

| Target RVA | Length | Source string in original DLL |
|---:|---:|---|
| `0x000BDD7C` | `0x25` | `Please click on a spot in the screen` |
| `0x000BDDA4` | `0x13` | ` Observe / Examine` |
| `0x000BDDC4` | `0x0D` | ` Hit / Knock` |
| `0x000BDE14` | `0x07` | ` Touch` |

The source strings are in the original DLL's `.data` section. Their lengths exactly match the patch write sizes, including the terminating NUL.

## Verified target executable

The repo's `AI6WIN.exe` is 987,136 bytes, PE32 x86, ImageBase `0x00400000`, PE timestamp `0x47DA398E`. The `GetPrivateProfileIntA` IAT RVA is `0x000B10B4`, which maps to VA `0x004B10B4`; this matches the user's prior local DUMPBIN output. The four original byte sequences at the target RVAs match the proxy's buffer lengths and are embedded as preconditions in `CaptionPatches.cpp`.

This ASI is a clean behavior port: it does not reuse the proxy DLL's code or keep the Direct3D forwarding layer. It reproduces only the four buffer replacements.
