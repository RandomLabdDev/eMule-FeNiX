// eMule Fenix - GPL-2.0-or-later. See license.txt.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// WM_COPYDATA.cbData counts bytes, not UTF-16 code units. Never inspect a
// terminator beyond the buffer Windows has supplied to the receiving window.
inline bool Fenix_IsValidCopyDataText(const void* data, size_t bytes)
{
    if (data == nullptr || bytes < 2 * sizeof(uint16_t)
        || bytes % sizeof(uint16_t) != 0 || bytes > 32767 * sizeof(uint16_t))
        return false;
    const auto* raw = static_cast<const unsigned char*>(data);
    const size_t characters = bytes / sizeof(uint16_t);
    for (size_t i = 0; i < characters; ++i) {
        uint16_t character;
        std::memcpy(&character, raw + i * sizeof(uint16_t), sizeof(character));
        if ((character == 0) != (i + 1 == characters))
            return false; // exactly one terminated, non-empty text value
    }
    return true;
}
