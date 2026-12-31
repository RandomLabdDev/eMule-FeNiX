// eMule Fenix - GPL-2.0-or-later. See license.txt.
#ifndef FENIX_MOD_DATA_STANDALONE
#include "stdafx.h"
#endif
#include "FenixModData.h"

#include <algorithm>
#include <limits>

namespace FenixModData {
namespace {
const size_t kMaxLine = 65536;
const size_t kMaxEntries = 2000000;

std::string Trim(const std::string& text)
{
    const auto begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos)
        return {};
    const auto end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

bool IgnoreLine(std::string& line, size_t lineNumber)
{
    if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);
    line = Trim(line);
    return line.empty() || line[0] == '#' || line.compare(0, 2, "//") == 0;
}

bool ParseUnsigned(const std::string& text, uint64_t maxValue, uint64_t& value)
{
    const std::string trimmed = Trim(text);
    if (trimmed.empty())
        return false;
    value = 0;
    for (const char ch : trimmed) {
        if (ch < '0' || ch > '9')
            return false;
        const unsigned digit = ch - '0';
        if (value > (maxValue - digit) / 10)
            return false;
        value = value * 10 + digit;
    }
    return true;
}

bool ParseCSV(const std::string& line, std::vector<std::string>& fields)
{
    fields.clear();
    size_t pos = 0;
    while (pos <= line.size()) {
        std::string field;
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t'))
            ++pos;
        if (pos < line.size() && line[pos] == '"') {
            ++pos;
            bool closed = false;
            while (pos < line.size()) {
                const char ch = line[pos++];
                if (ch != '"') {
                    field += ch;
                } else if (pos < line.size() && line[pos] == '"') {
                    field += '"';
                    ++pos;
                } else {
                    closed = true;
                    break;
                }
            }
            if (!closed)
                return false;
            while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t'))
                ++pos;
            if (pos < line.size() && line[pos] != ',')
                return false;
        } else {
            const size_t begin = pos;
            while (pos < line.size() && line[pos] != ',') {
                if (line[pos] == '"')
                    return false;
                ++pos;
            }
            field = Trim(line.substr(begin, pos - begin));
        }
        fields.push_back(field);
        if (pos == line.size())
            break;
        ++pos;
    }
    return true;
}

bool ParseHash(const std::string& text, std::array<uint8_t, 16>& hash)
{
    const std::string trimmed = Trim(text);
    // Historical lists sometimes omitted leading zeroes in ED2K hashes.
    if (trimmed.empty() || trimmed.size() > 32)
        return false;
    const std::string padded(32 - trimmed.size(), '0');
    const std::string full = padded + trimmed;
    for (size_t i = 0; i < 16; ++i) {
        uint8_t byte = 0;
        for (size_t j = 0; j < 2; ++j) {
            const char ch = full[2 * i + j];
            unsigned digit;
            if (ch >= '0' && ch <= '9') digit = ch - '0';
            else if (ch >= 'a' && ch <= 'f') digit = ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') digit = ch - 'A' + 10;
            else return false;
            byte = static_cast<uint8_t>((byte << 4) | digit);
        }
        hash[i] = byte;
    }
    return true;
}

bool FakeLess(const FakeEntry& lhs, const FakeEntry& rhs)
{
    if (lhs.hash != rhs.hash)
        return lhs.hash < rhs.hash;
    return lhs.size < rhs.size;
}
} // namespace

LoadResult CountryDatabase::Load(std::istream& input)
{
    LoadResult result;
    std::vector<CountryRange> ranges;
    std::string line;
    size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (IgnoreLine(line, lineNumber))
            continue;
        std::vector<std::string> fields;
        uint64_t first, last;
        if (line.size() > kMaxLine || !ParseCSV(line, fields) || fields.size() != 5
            || !ParseUnsigned(fields[0], UINT32_MAX, first)
            || !ParseUnsigned(fields[1], UINT32_MAX, last) || first > last
            || fields[2].size() != 2 || fields[4].empty()) {
            ++result.rejected;
            continue;
        }
        std::string code = fields[2];
        bool validCode = true;
        for (char& ch : code) {
            if (ch >= 'a' && ch <= 'z') ch -= ('a' - 'A');
            if (ch < 'A' || ch > 'Z') validCode = false;
        }
        if (!validCode) {
            ++result.rejected;
            continue;
        }
        CountryRange range;
        range.first = static_cast<uint32_t>(first);
        range.last = static_cast<uint32_t>(last);
        range.code = code;
        range.name = fields[4];
        ranges.push_back(range);
        if (ranges.size() > kMaxEntries) {
            result.error = "Too many country ranges";
            return result;
        }
    }
    if (input.bad() || (!input.eof() && input.fail())) {
        result.error = "Error reading country database";
        return result;
    }
    std::sort(ranges.begin(), ranges.end(), [](const CountryRange& lhs, const CountryRange& rhs) {
        return lhs.first < rhs.first || (lhs.first == rhs.first && lhs.last < rhs.last);
    });
    std::vector<CountryRange> merged;
    for (const auto& range : ranges) {
        if (!merged.empty()) {
            auto& previous = merged.back();
            if (range.first <= previous.last) {
                if (range.code != previous.code || range.name != previous.name) {
                    result.error = "Conflicting overlapping country ranges";
                    return result;
                }
                previous.last = (std::max)(previous.last, range.last);
                continue;
            }
            if (previous.last != UINT32_MAX && range.first == previous.last + 1
                && range.code == previous.code && range.name == previous.name) {
                previous.last = range.last;
                continue;
            }
        }
        merged.push_back(range);
    }
    if (merged.empty() && result.rejected != 0) {
        result.error = "Country database contains no valid ranges";
        return result;
    }
    m_ranges.swap(merged); // Failed reloads leave the active database intact.
    result.accepted = m_ranges.size();
    result.success = true;
    return result;
}

const CountryRange* CountryDatabase::FindNumericIP(uint32_t address) const
{
    const auto next = std::upper_bound(m_ranges.begin(), m_ranges.end(), address,
        [](uint32_t ip, const CountryRange& range) { return ip < range.first; });
    if (next == m_ranges.begin())
        return nullptr;
    const auto found = next - 1;
    return address <= found->last ? &*found : nullptr;
}

const CountryRange* CountryDatabase::FindNetworkIP(uint32_t address) const
{
    const uint32_t numeric = ((address & 0x000000FFu) << 24)
        | ((address & 0x0000FF00u) << 8)
        | ((address & 0x00FF0000u) >> 8)
        | ((address & 0xFF000000u) >> 24);
    return FindNumericIP(numeric);
}

LoadResult FakeDatabase::Load(std::istream& input)
{
    LoadResult result;
    std::vector<FakeEntry> entries;
    std::string line;
    size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (IgnoreLine(line, lineNumber))
            continue;
        const size_t firstComma = line.find(',');
        const size_t secondComma = firstComma == std::string::npos
            ? std::string::npos : line.find(',', firstComma + 1);
        FakeEntry entry;
        if (line.size() > kMaxLine || secondComma == std::string::npos
            || !ParseHash(line.substr(0, firstComma), entry.hash)
            || !ParseUnsigned(line.substr(firstComma + 1, secondComma - firstComma - 1),
                UINT64_MAX, entry.size) || entry.size == 0
            || (entry.title = Trim(line.substr(secondComma + 1))).empty()) {
            ++result.rejected;
            continue;
        }
        entries.push_back(entry);
        if (entries.size() > kMaxEntries) {
            result.error = "Too many fake entries";
            return result;
        }
    }
    if (input.bad() || (!input.eof() && input.fail())) {
        result.error = "Error reading fake database";
        return result;
    }
    std::stable_sort(entries.begin(), entries.end(), FakeLess);
    entries.erase(std::unique(entries.begin(), entries.end(), [](const FakeEntry& lhs, const FakeEntry& rhs) {
        return lhs.hash == rhs.hash && lhs.size == rhs.size;
    }), entries.end());
    if (entries.empty() && result.rejected != 0) {
        result.error = "Fake database contains no valid entries";
        return result;
    }
    m_entries.swap(entries);
    result.accepted = m_entries.size();
    result.success = true;
    return result;
}

const FakeEntry* FakeDatabase::Find(const uint8_t* hash, uint64_t size) const
{
    if (hash == nullptr)
        return nullptr;
    FakeEntry key;
    std::copy(hash, hash + key.hash.size(), key.hash.begin());
    key.size = size;
    const auto found = std::lower_bound(m_entries.begin(), m_entries.end(), key, FakeLess);
    return found != m_entries.end() && found->hash == key.hash && found->size == size
        ? &*found : nullptr;
}

} // namespace FenixModData
