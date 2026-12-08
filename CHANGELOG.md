# THE CHANGELOG (and prospect)
> of the JUSTOS
### Current stable version: [v0.0.7](#latest_stable)

***

## [Unversioned] / NET: N/A
- Scheduler

***

## [v0.0.8] / NET: N/A
### Important
- [ ] Improved folders stucture
- [x] Clang support for kernel
- [x] Enforced C23 standard for kernel
### Added
- [ ] С++ support
- [ ] ACPI library
- [x] *`lib/log.h`* - logging in kernel
- [x] Foundation for KASLR support
- [x] Implementation of ***realloc***, ***aligned_alloc***, ***aligned_realloc***
- [ ] Interrupts API
- [x] Approximate videomode setup
- [x] Correct processing of weak bindings
- [x] *`bootloader.h`* - file for the main definitions
- [x] Comments in BCF
### Modifed
- [x] Optimization of ***strlen***
- [x] New place for the *boot_info*

***

## [v0.0.7](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.7) / 2026-11-12 {#latest_stable}
- More documentation
- [Website](https://northernsturgeon.github.io/JustOS/) on Github Pages

## [v0.0.7-rc1](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.7-rc1) / 2026-11-02
### Common
- License!
- Fast heap verification
- Basic documentation
- Logo rendering
- Deployment on removable media
- Fixed UB in dynamic linker
- Stock TLS mechanism
- Fixed unalignment access and strict-aliasing issues
### API
- Renaming: *`libc.so`* -> *`klibc.so`*
- Changed return type for *rwlock_\*_crit* from `uint8_t` to `bool`
- Macro *rgb(r,g,b)* for color @ *`video.h`*

## [v0.0.7-alpha.1](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.7-alpha.1) / 2026-10-23
- Prototype of fast heap for small data
- Basic interrupt handling
- Implemented ***strlen***
- Optimized operations with *gorl* @ *`physmem.c`*
- Refactored ***printf***
- Fixed incorrect implementation of ***memmove***
- Using *<stdbool.h>* instead of defining `bool` manually

***

## [v0.0.6](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.6) / 2026-07-31
- Beautiful CHANGELOG
- TLS correct support
- Using standard header files for integer types
- *`physmem.c`* is now a part of kernel, not libc
- Cosmetic changes...

## [v0.0.6-alpha](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.6-alpha) / 2026-07-30
- TLS support prototype
- Now all loaded libraries will reserve memory

***

## [v0.0.5](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.5) / 2026-07-29
- Dynamic linking!
- Fixed incorrect implementation of min-heap for page allocator
- Optimizations and bugfixes...

## [v0.0.5-alpha](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.5-alpha) / 2026-07-28
- Size of stack is now configurable in BCF
- Dynamic linker works in VM
- Enabled SSE/SSE2 instructions
- Video framebuffer is no longer declared as `volatile`

***

## [v0.0.4](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.4) / 2026-06-02
- Improved building
- Preparations for dynamic linking support

***

## [v0.0.3](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.3) / 2026-05-23
- Developed memory manager
- Introduced bootloader configuration file in TSV format
- Separated kernel and it's stack
- Enforced C17 standard
- Bugfixes...

***

## [v0.0.2](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.2) / 2025-07-17
- Implemented ***printf***
- Bugfixes...

***

## [v0.0.1](https://github.com/NorthernSturgeon/JustOS/releases/tag/v0.0.1) / 2025-07-12
- Initial...