# MissingNo

Platform-independent, dependency-free Game Boy emulation library written in C99. No libc used.

## Usage

Add MissingNo to your CMake project with `add_subdirectory()`, and link against the `MissingNo::MissingNo` target:

```cmake
add_subdirectory(path/to/MissingNo)
target_link_libraries(your_target PRIVATE MissingNo::MissingNo)
```
```C
#include <MissingNo/MissingNo.h>
```

> This repository contains a Makefile. The only supported target is `make format`, which formats the entire project according to the rules defined in `.clang-format`. The Makefile is not intended to build the project.

## Platform Types

Edit `MissingNo.h` to make sure definitions of:
- `mn_u8` matches your platform's 8-bit unsigned integer (exact width)
- `mn_u16` matches your platform's 16-bit unsigned integer (exact width)
- `mn_i16` matches your platform's 16-bit signed integer (exact width)
- `mn_size` matches your platform's `size_t` equivalent

## License

This project is licensed under the MIT license. See LICENSE file for more details.

## Disclaimer

MissingNo is an independent open-source project and is not affiliated with, endorsed by, or sponsored by Nintendo or The Pokémon Company. This repository does not include or distribute copyrighted ROMs, BIOS/boot ROMs, or other proprietary assets.
