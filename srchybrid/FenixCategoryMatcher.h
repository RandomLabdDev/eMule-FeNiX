// MorphXT category-mask semantics, adapted for Fenix. GPL-2.0-or-later.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct FenixCategoryMask
{
    bool valid = false;
    struct Block
    {
        bool present = false;
        bool empty = false;
        std::vector<std::vector<std::wstring>> groups;
    };
    // all: OR of AND groups; any: AND of OR groups; none: OR of NOR groups.
    Block blocks[3];
};

// Advanced masks are composed of <all(...)>, <any(...)>, <none(...)>.
// ':' separates groups, '|' separates tokens. Blocks may be omitted or empty.
// Unknown/duplicate/nested/malformed blocks are rejected, not silently ignored.
bool Fenix_ParseCategoryMask(const std::wstring& text, FenixCategoryMask& out);
bool Fenix_CategoryMaskMatches(const FenixCategoryMask& mask, const std::wstring& filename);
bool Fenix_CategoryWildcardMatches(const std::wstring& pattern, const std::wstring& filename);

struct FenixCategorySizeRange
{
    bool enabled = false;
    std::uint64_t minimum = 0;
    std::uint64_t maximum = 0; // 0 means no upper bound.
    bool IsValid() const;
    bool Matches(std::uint64_t size) const;
};

// Exact integer bytes: never floating point, no partial parse or overflow.
bool Fenix_ParseCategorySize(const std::wstring& text, std::uint64_t& value);
