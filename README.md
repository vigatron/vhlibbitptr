# VHBitPtr — Bitstream Pointer Class

![Language](https://img.shields.io/badge/Language-C%2B%2B17-blue)
![Version](https://img.shields.io/badge/Version-0.1.0-brightgreen)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-orange)
![License](https://img.shields.io/badge/License-MIT-yellow)
![Author](https://img.shields.io/badge/Author-V01G04A81-lightgrey)
![Date](https://img.shields.io/badge/Date-2026-informational)

## Description

**VHBitPtr** is a lightweight C++ class designed for efficient bit-level manipulation and bitstream processing. It provides granular read and write operations for variable-length bit fields (1 to 16 bits) directly into memory buffers, with native support for both forward and reverse bit ordering.

## External Dependencies

Внешние библиотеки и зависимости не используются. Проект не содержит submodules и зависит только от стандартной библиотеки C++17 (`<cstdint>`).

---

## Library Metadata

- **Class Name:** `VHBitPtr`
- **Namespace:** `vhlib`
- **Version:** 0.1.0
- **Source File:** `src/mods/VHBitPtr/VHBitPtr.cpp` / `src/mods/VHBitPtr/VHBitPtr.hpp`
- **Author:** V01G04A81
- **Copyright:** Copyright 2026 V01G04A81
- **License:** MIT
- **Language:** C++17 or higher (relies on `<cstdint>`)

---

## Key Features

- **Granular Bit Operations:** Read and write 1, 2, 3, 4 (half-byte/nibble), 5, 6, 7, 8 (byte), and 16 (word) bits at a time.
- **Bidirectional Processing:** Supports both forward (MSB-first) and reverse (LSB-first) bit ordering via a simple configuration flag (`rev`).
- **Peek Operations:** Non-destructive read methods (`TBit`, `T2Bts`, `T3Bts`, `THalf`, `T5Bts`, `T6Bts`, `T7Bts`, `TByte`, `TWord`) allow inspecting data without advancing the internal bit pointer.
- **Zero Overhead:** Minimal state (pointer, bit count, capacity, reverse flag, and optional safety callback). No dynamic memory allocation.
- **Alignment Utilities:** Built-in methods to query current bit/byte counts and align the pointer to the next byte boundary seamlessly.
- **Safety Checks & Callback:** Mandatory buffer capacity bounds checking, null/overflow/underflow protection, and an optional `SafetyCallback` for error notification.

---

## API Reference

### Constructors & Initialization

| Method | Description |
| --- | --- |
| `VHBitPtr()` | Default constructor (null pointer, 0 bits, forward mode, zero capacity). |
| `VHBitPtr(u8 *pa, u32 bits, bool rev, u32 capacity_bits)` | Initialize with memory pointer, starting bit offset, direction, and buffer capacity in bits (`0` = zero capacity). |
| `void set(u8 *pa, u32 bits, bool rev, u32 capacity_bits)` | Re-initialize or update the pointer, bit count, direction, and buffer capacity in bits. |
| `void setCapacity(u32 capacity_bits)` | Set buffer capacity in bits (`0` = zero capacity). |
| `void setSafetyCallback(SafetyCallback cb, void* user = nullptr)` | Install or clear the safety callback. |
| `SafetyCallback safetyCallback() const` | Get the current safety callback. |
| `void* safetyUser() const` | Get the callback user context. |

### Write Operations (Put)

| Method | Description |
| --- | --- |
| `void PBit0()` / `void PBit1()` | Write a single `0` or `1` bit. |
| `void PBit(u8 b)` | Write a single bit based on boolean/integer value. |
| `void P2Bts(u8 v)` ... `void P7Bts(u8 v)` | Write 2 to 7 bits from the provided value (using bitmask iteration). |
| `void PHalf(u8 v)` | Write a 4-bit half-byte (nibble). |
| `void PByte(u8 v)` | Write a full 8-bit byte. |
| `void PWord(u16 w)` | Write a 16-bit word (two consecutive bytes). |

### Read Operations (Get)

| Method | Description |
| --- | --- |
| `u8 GBit()` | Read a single bit. |
| `u8 G2Bts()` | Read 2 bits. |
| `u8 G3Bts()` | Read 3 bits. |
| `u8 GHalf()` | Read 4 bits (half-byte). |
| `u8 G5Bts()` | Read 5 bits. |
| `u8 G6Bts()` | Read 6 bits. |
| `u8 G7Bts()` | Read 7 bits. |
| `u8 GByte()` | Read 8 bits (full byte). |
| `u16 GWord()` | Read 16 bits (word), respecting the `rev` endianness flag. |

### Peek Operations (Test)

| Method | Description |
| --- | --- |
| `u8 TBit()` | Read 1 bit *without* advancing the internal bit counter. |
| `u8 T2Bts()` | Read 2 bits without advancing. |
| `u8 T3Bts()` | Read 3 bits without advancing. |
| `u8 THalf()` | Read 4 bits without advancing. |
| `u8 T5Bts()` | Read 5 bits without advancing. |
| `u8 T6Bts()` | Read 6 bits without advancing. |
| `u8 T7Bts()` | Read 7 bits without advancing. |
| `u8 TByte()` | Read 8 bits without advancing. |
| `u16 TWord()` | Read 16 bits without advancing. |

### Utility & State

| Method | Description |
| --- | --- |
| `u32 bitscnt()` | Get the total number of bits processed. |
| `u32 bytescnt()` | Get the total number of bytes consumed/produced (including partial bytes). |
| `u8 lastbyte()` | Returns `1` if there is a partial byte, `0` otherwise. |
| `void setr(bool r)` | Set the reverse direction flag (`true` for reverse, `false` for forward). |
| `void align()` | Forward: round `bcnt` up to the next byte boundary. Reverse: round `bcnt` down to the byte boundary. |

---

## Basic Usage Examples

### Writing and Reading a Bitstream

```cpp
#include <cstdint>
#include <iostream>
#include <vhlibbitptr/VHBitPtr.hpp>

using namespace vhlib;

int main() {
    uint8_t buffer[4] = {}; // 4-byte buffer initialized to zero
    const u32 capacity = sizeof(buffer) * 8;

    // 1. Initialize for writing (forward mode)
    VHBitPtr writer(buffer, 0, false, capacity);

    // Write a 3-bit value (e.g., 5 = 101 in binary)
    writer.P3Bts(5);

    // Write a 4-bit half-byte (nibble)
    writer.PHalf(0x0C); // 12

    // Write a full byte
    writer.PByte(0xAB);

    // 2. Initialize for reading from the same buffer
    VHBitPtr reader(buffer, 0, false, capacity);

    // Read 2 bits (part of the 3-bit value)
    uint8_t val2 = reader.G2Bts();

    // Read next 1 bit (completing the 3-bit value)
    uint8_t val1 = reader.GBit();

    // Read the 4-bit half-byte
    uint8_t half = reader.GHalf();

    // Read the full byte
    uint8_t byte = reader.GByte();

    std::cout << "Bits read: " << (int)val2 << ", " << (int)val1
              << " | Half: 0x" << std::hex << (int)half
              << " | Byte: 0x" << (int)byte << std::endl;

    return 0;
}
```

### Peek Operation (Non-destructive Read)

```cpp
uint8_t buffer[1] = {0};
const vhlib::u32 capacity = sizeof(buffer) * 8;
vhlib::VHBitPtr ptr(buffer, 0, false, capacity);

ptr.PByte(0x5A); // Write 0101 1010
ptr.set(buffer, 0, false, capacity); // Reset to beginning

// Peek at the first 4 bits without advancing the pointer
uint8_t peeked = ptr.THalf();
// ptr.bitscnt() is still 0 here!

// Now actually read them, advancing the pointer
uint8_t actual = ptr.GHalf();
```

---

## Implementation Details & Notes

### Bit Ordering (`rev` flag)
- **Forward (`rev = false`)**: Bits are processed from MSB to LSB within each byte (standard network/big-endian bit order). The bit counter `bcnt` increments.
- **Reverse (`rev = true`)**: Bits are processed from LSB to MSB. The bit counter `bcnt` decrements, allowing backward parsing of bitstreams.

### Read/Write/Peek Symmetry
The class provides a complete matching set of write (`P*`), read (`G*`), and peek (`T*`) methods for all supported widths:
`P2Bts/P3Bts/PHalf/P5Bts/P6Bts/P7Bts/PByte/PWord`
↔ `G2Bts/G3Bts/GHalf/G5Bts/G6Bts/G7Bts/GByte/GWord`
↔ `T2Bts/T3Bts/THalf/T5Bts/T6Bts/T7Bts/TByte/TWord`.

### Safety Callback
```cpp
enum class SafetyError : u8 {
    None = 0,
    NullPointer,
    BitUnderflow,
    BitOverflow,
    OutOfBounds,
    AlignOverflow,
    InvalidArgument
};

using SafetyCallback =
    void (*)(void* user, SafetyError code, const VHBitPtr* self) noexcept;
```

The callback is invoked when a safety check fails (null pointer, reverse underflow,
forward overflow, access outside capacity, align overflow, invalid `setr`).
On error the operation is fully aborted: memory is not accessed, `bcnt` and the
buffer are unchanged; reads return `0`, writes are no-ops. Multi-bit operations
validate the whole range before touching memory, so no partial writes occur.
If the callback is `nullptr`, the operation is still safely aborted.

### Memory Layout
The class maintains the following state variables:
- `u8 *ptr`: Pointer to the base of the memory buffer.
- `u32 bcnt`: Total number of bits processed (acts as the bit-level offset).
- `u32 cap_bits`: Buffer capacity in bits (`0` = zero capacity).
- `bool rv`: Reverse mode flag.
- `SafetyCallback cb_`: Optional safety callback.
- `void* cb_user_`: Optional callback user context.

---

## Integration & Requirements

### Requirements
- C++17 or higher (relies on `<cstdint>` for fixed-width integer types `uint8_t`, `uint16_t`, `uint32_t`).
- The caller is responsible for providing a valid buffer and its real size in bits via `capacity_bits`.
- Null pointer, buffer capacity bounds, and arithmetic overflow/underflow are always checked.
- A zero capacity describes an empty buffer: any access fails with `OutOfBounds`.
- For backward compatibility, `<vhlibbitptr.hpp>` forwards to `<vhlibbitptr/VHBitPtr.hpp>`.
- The class is not thread-safe: concurrent access to the same instance is not allowed.

### Build & Installation
Build instructions, sanitizer builds, installation, and CMake package usage are described in [docs/build.md](docs/build.md).

### Alignment
The `align()` method is highly useful when transitioning from bit-level operations to byte-level operations (e.g., before writing a standard `PByte` or `PWord` to ensure the stream is byte-aligned). In forward mode it rounds `bcnt` up to the next byte boundary; in reverse mode it rounds `bcnt` down to the previous byte boundary.

---

## License

Copyright 2026 V01G04A81

This project is distributed under the MIT License. See [LICENSE](LICENSE).
