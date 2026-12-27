# Third-party notices

## ViceHook SDK

`SDK/inc` and `SDK/lib/ViceHook.lib` come from ViceHook
(<https://github.com/0x000NULL/vicehook>), MIT licence. ViceHook.dll itself is not
included in this package; install it from its own release.

The ViceHook SDK's `natives.h` and `NativeDB` data are not used by this plugin, so
their CC BY 4.0 notice does not apply to the built file.

## libc++ and compiler-rt

The prebuilt `GTAndroidLink.asi` in the release zip was cross-compiled with Zig and
links LLVM's libc++ and compiler-rt statically. Both are under the Apache License
2.0 with LLVM exceptions (<https://llvm.org/>).

## Windows

The plugin calls `winsqlite3.dll`, UI Automation and other Windows components that
are part of Windows. It does not redistribute them.
