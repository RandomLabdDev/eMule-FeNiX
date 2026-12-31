// eMule Fenix - GPL-2.0-or-later. See license.txt.
#pragma once

#include <array>
#include <cstdint>
#include <istream>
#include <string>
#include <vector>

namespace FenixModData {

struct LoadResult {
    bool success = false;
    size_t accepted = 0;
    size_t rejected = 0;
    std::string error;
};

struct CountryRange {
    uint32_t first = 0;
    uint32_t last = 0;
    std::string code;
    std::string name;
};

class CountryDatabase {
public:
    // Legacy ip-to-country.csv: start,end,ISO2,ISO3,country name.
    // Numeric addresses are big-endian numbers (1.2.3.4 == 0x01020304).
    LoadResult Load(std::istream& input);
    const CountryRange* FindNumericIP(uint32_t address) const;
    // eMule stores IPv4 addresses in inet_addr/Windows network order.
    const CountryRange* FindNetworkIP(uint32_t address) const;
    size_t Size() const { return m_ranges.size(); }
    void Clear() { m_ranges.clear(); }
private:
    std::vector<CountryRange> m_ranges;
};

struct FakeEntry {
    std::array<uint8_t, 16> hash{};
    uint64_t size = 0;
    std::string title;
};

class FakeDatabase {
public:
    // MorphXT fakes.dat: ED2K hash,file size,real title (may contain commas).
    LoadResult Load(std::istream& input);
    const FakeEntry* Find(const uint8_t* hash, uint64_t size) const;
    size_t Size() const { return m_entries.size(); }
    void Clear() { m_entries.clear(); }
private:
    std::vector<FakeEntry> m_entries;
};

} // namespace FenixModData
