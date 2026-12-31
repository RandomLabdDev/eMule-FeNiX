// Local informational Fincan hash lookup, adapted from Xtreme. GPL-2.0-or-later.
#pragma once
#include <array>
#include <cstddef>
#include <istream>
#include <set>

class FenixCommunityHashList
{
public:
    using Hash = std::array<unsigned char, 16>;
    // Real emfriends.met format. Never stores names, IPs, ports or timestamps.
    // A failed load keeps the previous complete set; no partial adoption.
    bool Load(std::istream& input);
    bool Contains(const unsigned char* hash) const;
    void Clear() { m_hashes.clear(); }
    std::size_t Size() const { return m_hashes.size(); }
    static constexpr std::size_t MaxBytes = 16 * 1024 * 1024;
    static constexpr std::size_t MaxRecords = 100000;
    static constexpr std::size_t MaxTagsPerRecord = 1024;
private:
    std::set<Hash> m_hashes;
};
