// Xtreme 8.1 DLP.cpp loads Fincan userhashes from emfriends.met then looks up
// exact hashes. This adaptation imports only a local file and is informational.
// GPL-2.0-or-later. No automatic HTTP request, nickname rule, score or ban.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixCommunityHashList.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace
{
class Reader
{
public:
    explicit Reader(const std::vector<unsigned char>& bytes) : m_bytes(bytes) {}
    std::size_t Remaining() const { return m_bytes.size() - m_position; }
    bool Skip(std::size_t bytes) {
        if (bytes > Remaining()) return false;
        m_position += bytes;
        return true;
    }
    bool Read8(unsigned char& value) {
        if (Remaining() == 0) return false;
        value = m_bytes[m_position++];
        return true;
    }
    bool Read16(std::uint16_t& value) {
        if (Remaining() < 2) return false;
        value = static_cast<std::uint16_t>(m_bytes[m_position]
            | (static_cast<std::uint16_t>(m_bytes[m_position + 1]) << 8));
        m_position += 2;
        return true;
    }
    bool Read32(std::uint32_t& value) {
        if (Remaining() < 4) return false;
        value = static_cast<std::uint32_t>(m_bytes[m_position])
            | (static_cast<std::uint32_t>(m_bytes[m_position + 1]) << 8)
            | (static_cast<std::uint32_t>(m_bytes[m_position + 2]) << 16)
            | (static_cast<std::uint32_t>(m_bytes[m_position + 3]) << 24);
        m_position += 4;
        return true;
    }
    bool ReadHash(FenixCommunityHashList::Hash& hash) {
        if (Remaining() < hash.size()) return false;
        std::copy_n(m_bytes.begin() + m_position, hash.size(), hash.begin());
        m_position += hash.size();
        return true;
    }
    bool SkipTag() {
        unsigned char wireType = 0;
        if (!Read8(wireType)) return false;
        if ((wireType & 0x80) != 0) {
            if (!Skip(1)) return false; // compact one-byte name ID.
        } else {
            std::uint16_t nameLength = 0;
            if (!Read16(nameLength) || !Skip(nameLength)) return false;
        }
        const unsigned char type = wireType & 0x7f;
        std::uint16_t shortLength = 0;
        std::uint32_t longLength = 0;
        unsigned char byteLength = 0;
        switch (type) {
        case 0x01: return Skip(16); // HASH
        case 0x02: return Read16(shortLength) && Skip(shortLength); // STRING
        case 0x03: case 0x04: return Skip(4); // UINT32 / FLOAT32
        case 0x05: case 0x09: return Skip(1); // BOOL / UINT8
        case 0x06: // BOOLARRAY: eMule 0.42e.29+ legacy wire formula.
            return Read16(shortLength) && Skip(static_cast<std::size_t>(shortLength) / 8 + 1);
        case 0x07: return Read32(longLength) && Skip(longLength); // BLOB
        case 0x08: return Skip(2); // UINT16
        case 0x0a: return Read8(byteLength) && Skip(byteLength); // BSOB
        case 0x0b: return Skip(8); // UINT64
        default:
            if (type >= 0x11 && type <= 0x20) return Skip(type - 0x10); // STR1..16
            return false; // An unknown size/type cannot be safely skipped.
        }
    }
private:
    const std::vector<unsigned char>& m_bytes;
    std::size_t m_position = 0;
};

bool Nonzero(const FenixCommunityHashList::Hash& hash)
{
    return std::any_of(hash.begin(), hash.end(), [](unsigned char value) { return value != 0; });
}
}

bool FenixCommunityHashList::Load(std::istream& input)
{
    std::vector<unsigned char> bytes;
    char buffer[4096];
    while (input.good()) {
        input.read(buffer, sizeof(buffer));
        const auto count = input.gcount();
        if (count < 0 || static_cast<std::size_t>(count) > MaxBytes - bytes.size())
            return false;
        const auto* begin = reinterpret_cast<const unsigned char*>(buffer);
        bytes.insert(bytes.end(), begin, begin + count);
    }
    if (input.bad()) return false;
    Reader reader(bytes);
    unsigned char header = 0;
    std::uint32_t count = 0;
    if (!reader.Read8(header) || header != 0x0e || !reader.Read32(count)
        || count > MaxRecords || count > reader.Remaining() / 34)
        return false;
    std::set<Hash> proposed;
    for (std::uint32_t record = 0; record < count; ++record) {
        Hash hash{};
        std::uint32_t tags = 0;
        if (!reader.ReadHash(hash) || !reader.Skip(14) || !reader.Read32(tags)
            || tags > MaxTagsPerRecord)
            return false;
        for (std::uint32_t tag = 0; tag < tags; ++tag)
            if (!reader.SkipTag()) return false;
        if (Nonzero(hash)) proposed.insert(hash);
    }
    if (reader.Remaining() != 0) return false;
    m_hashes.swap(proposed);
    return true;
}

bool FenixCommunityHashList::Contains(const unsigned char* hash) const
{
    if (hash == nullptr) return false;
    Hash value;
    std::copy_n(hash, value.size(), value.begin());
    return Nonzero(value) && m_hashes.find(value) != m_hashes.end();
}
