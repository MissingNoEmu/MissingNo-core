# MissingNo Public API

This document describes how to use the public interface defined in
`include/MissingNo/MissingNo.h`.

MissingNo is a C99, dependency-free Game Boy emulation library. It performs no
dynamic allocation and does not require libc functions. All emulator state lives
in a caller-owned `MissingNoCore`, and all output buffers are caller-owned unless
explicitly returned as a pointer into the core.

## Platform types

The header defines platform-sized aliases. Adjust their definitions in
`MissingNo.h` to match the target platform before building:

| Type | Required width / meaning |
| --- | --- |
| `mn_u8` | exact-width 8-bit unsigned integer |
| `mn_i8` | exact-width 8-bit signed integer |
| `mn_u16` | exact-width 16-bit unsigned integer |
| `mn_i16` | exact-width 16-bit signed integer |
| `mn_size` | unsigned type equivalent to the platform's `size_t`; must be at least 32-bit and large enough to hold `missingno_core_size()` and `missingno_state_size()` |
| `mn_bool` | boolean type (`_Bool` by default) |

Boolean constants are `MN_TRUE` and `MN_FALSE`. `MissingNoInputs` is an alias for
`MN_Inputs`, and `MissingNoCore` is an opaque alias for the emulator core struct.

## Core lifetime

### `mn_size missingno_core_size(void)`

Returns the number of bytes required to store a `MissingNoCore`. The caller must
allocate that many bytes and pass the memory as a `MissingNoCore*`. The allocation
must be suitably aligned for `MissingNoCore` (for example, by using a platform
allocator or a properly aligned static buffer). The core contains internal ROM
and memory buffers and is typically several megabytes in size.

The core is fully owned by the caller. MissingNo never allocates or frees it.

### `mn_bool missingno_init(MissingNoCore* ctx, const mn_u8* buffer)`

Initializes `ctx` with a cartridge ROM image from `buffer`.

- Both arguments must be non-null.
- `buffer` must contain a complete cartridge ROM image with a valid header. At
  minimum, the header bytes through `0x14F` must be readable, and the buffer must
  contain the full ROM size reported by `missingno_cartROM_size(buffer)`.
- The ROM size is read from header address `0x148`. Supported ROMs must be no
  larger than 2 MiB (`0x200000` bytes), matching the core's internal ROM buffer.
  A size of `0` or larger than 2 MiB causes initialization to fail.
- On success, `ctx` is zeroed and initialized from a DMG post-boot state:
  CPU registers and `PC` are set, PPU state is initialized, the framebuffer is
  cleared, and the cartridge MBC type is selected from header address `0x147`
  (MBC1, MBC2, MBC3, MBC5, or no MBC).
- MissingNo does not run a boot ROM; execution starts at the post-boot entry
  point (`PC = 0x0100`).
- The ROM bytes are copied into `ctx`, so the caller's ROM buffer is not retained
  and may be released after initialization.
- Initialization does not load battery save data automatically. Use
  `missingno_cartRAM()` to load cartridge RAM contents after initialization.
- Returns `MN_TRUE` on success and `MN_FALSE` if an argument is null or the ROM
  size is unsupported. On an invalid-size failure, `ctx` is not modified.

## Cartridge helpers

### `mn_size missingno_cartROM_size(const mn_u8* buffer)`

Reads the ROM size byte at header offset `0x148` and returns the corresponding
size in bytes. Returns `0` for unrecognized header values. `buffer` must point
to at least the cartridge header.

Standard sizes returned include 32 KiB, 64 KiB, 128 KiB, 256 KiB, 512 KiB, 1 MiB,
2 MiB, 4 MiB, and 8 MiB, plus the additional size codes supported by the header
parser. Note that `missingno_init()` only accepts ROM sizes up to 2 MiB.

### `mn_size missingno_cartRAM_size(const mn_u8* buffer)`

Reads the cartridge RAM size byte at header offset `0x149` and returns the
reported RAM size in bytes. Common values are `0`, 2 KiB, 8 KiB, 32 KiB, 64 KiB,
and 128 KiB. Returns `0` for unrecognized values. `buffer` must point to at least
the cartridge header.

This value is the save-data size for the cartridge. It is not the capacity of the
internal cart RAM buffer; see `missingno_cartRAM()`.

### `mn_u8* missingno_cartRAM(MissingNoCore* ctx)`

Returns a pointer to the internal raw cartridge RAM buffer, or a null pointer if
`ctx` is null.

- The buffer has a fixed capacity of 128 KiB (`0x20000` bytes).
- The pointer is mutable and remains valid for the lifetime of `ctx`. The library
  does not allocate or free it.
- Frontends can read and write this buffer directly to persist or restore save
  files. Use `missingno_cartRAM_size(rom_buffer)` (or the cartridge's reported
  RAM size, capped at 128 KiB) to determine how many bytes belong in the save
  file.
- This is the flat backing storage for cartridge RAM. Writing through this pointer
  changes RAM directly, independent of memory-mapped banking registers.
- The buffer is included in emulator state snapshots.

## Input and execution

### `void missingno_tick(MissingNoCore* ctx, const MissingNoInputs* inputs)`

Advances the emulator by one tick step, progressing the CPU, timer, and PPU.
Call this repeatedly to run the emulator. A standard Game Boy frame is
approximately 70,224 ticks.

- `ctx` must be an initialized, non-null core.
- If `inputs` is non-null, its button state is copied into the core before
  stepping. If `inputs` is null, the previously stored input state is retained.
- Button fields are `MN_TRUE` when pressed and `MN_FALSE` when released.
- The framebuffer and cartridge RAM are updated in place as emulation runs.
- Input state is restored by state deserialization; a following non-null
  `inputs` argument to `missingno_tick()` replaces it.

`MN_Inputs` contains the following fields, all of type `mn_bool`:

```c
typedef struct {
    mn_bool DPadL;
    mn_bool DPadR;
    mn_bool DPadU;
    mn_bool DPadD;
    mn_bool A;
    mn_bool B;
    mn_bool Select;
    mn_bool Start;
} MN_Inputs;
```

## Video output

### `const mn_u8* missingno_framebuffer(MissingNoCore* ctx)`

Returns a pointer to the internal framebuffer, or a null pointer if `ctx` is
null. The framebuffer is owned by the core and remains valid for the lifetime of
`ctx`.

- Dimensions are `MN_WIDTH` (160) by `MN_HEIGHT` (144).
- Storage is row-major, top-to-bottom and left-to-right: the pixel at `(x, y)`
  is at `framebuffer[y * MN_WIDTH + x]`.
- Each byte is a palette-mapped shade value in the range `0..3`, not a raw BG or
  sprite color ID. The PPU applies `BGP`, `OBP0`, and `OBP1` when rendering.
- The library does not map shades to RGB values; the frontend chooses its own
  palette mapping for shades `0..3`.
- The buffer holds the last finished frame. `missingno_tick()` replaces it once per
  frame, at the start of VBlank, so it never contains parts of two frames. It is
  blank (all `0`) after `missingno_init()` and while the game has the LCD turned off.
- Treat the returned memory as read-only. Do not free it.
- Snapshots contain the frame that was being drawn. After a snapshot is restored, the
  buffer shows that frame until the next one is finished.

## Header and ROM inspection

### `MissingNo_Verification missingno_verify(MissingNoCore* ctx)`

Checks the cartridge ROM in an initialized core and returns:

- `MN_OK` if all checks pass.
- `MN_NINTENDO_GRAPHIC` if the Nintendo logo bytes at `0x104..0x133` do not match.
- `MN_HEADER_CHECKSUM` if the header checksum over `0x134..0x14C` does not match
  the stored checksum at `0x14D`.
- `MN_GLOBAL_CHECKSUM` if the global checksum does not match the stored value at
  `0x14E..0x14F`.

Checks are performed in the order listed above, and the first failure is returned.
`ctx` must be non-null and initialized; this function assumes a valid core.

### `void missingno_game_title(MissingNoCore* ctx, char* write_back_buffer)`

Copies the 15-byte game title from ROM header offsets `0x134..0x142` into
`write_back_buffer` and writes a NUL terminator at index `15`.

- `write_back_buffer` must have space for at least 16 bytes.
- The title is copied as raw header bytes; padding characters are not trimmed.
- `ctx` must be non-null and initialized.

## State snapshots

### `mn_size missingno_state_size(void)`

Returns the exact number of bytes required for a state snapshot buffer. The size
is fixed for a given state format version; call this function rather than
hardcoding a size. For state format version 1, it is currently 171,053 bytes.

### `mn_bool missingno_state_serialize(const MissingNoCore* ctx, mn_u8* buffer, mn_size size)`

Serializes the complete mutable emulator state into `buffer`.

- Both `ctx` and `buffer` must be non-null.
- `size` must be at least `missingno_state_size()`; only
  `missingno_state_size()` bytes are written.
- Returns `MN_TRUE` on success and `MN_FALSE` if arguments are invalid, the buffer
  is too small, or the core's ROM header reports an unsupported ROM size.
- The snapshot includes CPU registers and flags, memory regions, cartridge RAM,
  MBC state, PPU/Video state, framebuffer, timer state, and input state.
- Cartridge ROM bytes are not stored. Instead, the snapshot records the ROM size
  and a 32-bit FNV-1a ROM fingerprint.
- The format is versioned and uses explicit little-endian fields so it is not
  affected by struct padding or the target's `mn_size` width. Its format version 1
  header is:

  | Offset | Size | Field |
  | --- | --- | --- |
  | 0 | 4 | magic bytes `MNST` |
  | 4 | 4 | format version (`1`) |
  | 8 | 4 | total snapshot size |
  | 12 | 4 | ROM size in bytes |
  | 16 | 4 | 32-bit FNV-1a ROM fingerprint |
  | 20 | 4 | 32-bit FNV-1a payload checksum |
  | 24 | remainder | serialized emulator state payload |

- Treat the payload as opaque data managed by this API.
- Snapshot buffers are caller-owned. MissingNo performs no allocation and does
  not retain the buffer.

### `mn_bool missingno_state_deserialize(MissingNoCore* ctx, const mn_u8* buffer, mn_size size)`

Restores a snapshot into an initialized core.

- Both `ctx` and `buffer` must be non-null.
- `ctx` must already have been initialized with `missingno_init()` using the same
  ROM as the snapshot; the ROM size and FNV-1a fingerprint must match.
- `size` must equal `missingno_state_size()` exactly.
- The header magic, format version, total size, ROM fingerprint, payload checksum,
  and serialized value ranges are validated before the core is modified.
- On success, returns `MN_TRUE` and restores the complete mutable emulator state,
  including cartridge RAM and the framebuffer.
- On any validation or compatibility failure, returns `MN_FALSE` and leaves `ctx`
  unchanged.
- To restore a snapshot, initialize the core with the cartridge ROM first, then
  call `missingno_state_deserialize()`.

## Minimal lifecycle example

```c
#include <MissingNo/MissingNo.h>

/* Allocate missingno_core_size() bytes with alignment suitable for MissingNoCore. */
void* core_storage = /* platform allocation */;
MissingNoCore* core = (MissingNoCore*)core_storage;

if (!missingno_init(core, rom_bytes)) {
    /* Invalid ROM / unsupported size */
    return;
}

char title[16];
missingno_game_title(core, title);

MissingNoInputs inputs = {0};
for (;;) {
    inputs.A = a_pressed ? MN_TRUE : MN_FALSE;
    missingno_tick(core, &inputs);

    /* At the desired frame boundary: */
    const mn_u8* framebuffer = missingno_framebuffer(core);
    (void)framebuffer; /* index with y * MN_WIDTH + x; values are 0..3 */
}
```

For battery save files, use `missingno_cartRAM()` together with the cartridge's
RAM size from `missingno_cartRAM_size()`. For save-state files, allocate
`missingno_state_size()` bytes and use `missingno_state_serialize()` /
`missingno_state_deserialize()`. Always initialize the core with the same ROM
before deserializing a state snapshot.
