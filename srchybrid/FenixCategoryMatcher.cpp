// Category grouping follows khaos' MorphXT 12.6 ApplyFilterMask algorithm.
// The upstream eMule/MorphXT license is GPL-2.0-or-later.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixCategoryMatcher.h"
#include <cwctype>
#include <limits>
#include <utility>

namespace
{
std::wstring Lower(std::wstring text)
{
    for (wchar_t& ch : text)
        ch = static_cast<wchar_t>(std::towlower(ch));
    return text;
}

std::wstring Trim(const std::wstring& text)
{
    const auto first = text.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
        return {};
    return text.substr(first, text.find_last_not_of(L" \t\r\n") - first + 1);
}

std::vector<std::wstring> SplitNonempty(const std::wstring& text, wchar_t separator)
{
    std::vector<std::wstring> values;
    if (text.empty())
        return values;
    std::size_t begin = 0;
    for (;;) {
        const auto end = text.find(separator, begin);
        if (end != begin)
            values.push_back(text.substr(begin, end == std::wstring::npos ? end : end - begin));
        if (end == std::wstring::npos)
            break;
        begin = end + 1;
        if (begin == text.size())
            break;
    }
    return values;
}

bool MatchToken(const std::wstring& token, const std::wstring& filename)
{
    return token.find_first_of(L"*?") != std::wstring::npos
        ? Fenix_CategoryWildcardMatches(token, filename)
        : filename.find(token) != std::wstring::npos;
}
}

bool Fenix_ParseCategoryMask(const std::wstring& text, FenixCategoryMask& out)
{
    const std::wstring mask = Lower(Trim(text));
    if (mask.empty() || mask.size() > 65536 || mask.find(L'\0') != std::wstring::npos)
        return false;
    FenixCategoryMask parsed;
    std::size_t position = 0;
    bool found = false;
    while (position < mask.size()) {
        while (position < mask.size() && std::iswspace(mask[position]))
            ++position;
        if (position == mask.size())
            break;
        int type = -1;
        std::size_t length = 0;
        if (mask.compare(position, 5, L"<all(") == 0) { type = 0; length = 5; }
        else if (mask.compare(position, 5, L"<any(") == 0) { type = 1; length = 5; }
        else if (mask.compare(position, 6, L"<none(") == 0) { type = 2; length = 6; }
        if (type < 0 || parsed.blocks[type].present)
            return false;
        position += length;
        const auto end = mask.find(L")>", position);
        if (end == std::wstring::npos)
            return false;
        const std::wstring body = mask.substr(position, end - position);
        if (body.find_first_of(L"<>") != std::wstring::npos)
            return false;
        auto& block = parsed.blocks[type];
        block.present = true;
        block.empty = body.empty();
        for (const auto& group : SplitNonempty(body, L':'))
            block.groups.push_back(SplitNonempty(group, L'|'));
        found = true;
        position = end + 2;
    }
    if (!found)
        return false;
    parsed.valid = true;
    out = std::move(parsed); // Failure never changes the caller's parsed mask.
    return true;
}

bool Fenix_CategoryMaskMatches(const FenixCategoryMask& mask, const std::wstring& filename)
{
    if (!mask.valid)
        return false;
    const std::wstring name = Lower(filename);
    for (int type = 0; type < 3; ++type) {
        const auto& block = mask.blocks[type];
        if (!block.present || block.empty)
            continue;
        bool passed = type == 1;
        for (const auto& group : block.groups) {
            bool groupPassed = type != 1;
            for (const auto& token : group) {
                const bool matched = MatchToken(token, name);
                if (type == 0 && !matched) groupPassed = false;
                if (type == 1 && matched) groupPassed = true;
                if (type == 2 && matched) groupPassed = false;
            }
            if (type == 1 && !groupPassed) passed = false;
            if (type != 1 && groupPassed) passed = true;
        }
        if (!passed)
            return false;
    }
    return true;
}

bool Fenix_CategoryWildcardMatches(const std::wstring& pattern, const std::wstring& filename)
{
    // Equivalent to MorphXT wildcmp: '*' is any sequence, '?' one code unit.
    // Linear-space backtracking only to the most recent '*'; no recursion.
    std::size_t p = 0, n = 0, star = std::wstring::npos, restart = 0;
    while (n < filename.size()) {
        if (p < pattern.size() && (pattern[p] == L'?' || pattern[p] == filename[n])) {
            ++p;
            ++n;
        } else if (p < pattern.size() && pattern[p] == L'*') {
            star = p++;
            restart = n;
        } else if (star != std::wstring::npos) {
            p = star + 1;
            n = ++restart;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == L'*')
        ++p;
    return p == pattern.size();
}

bool FenixCategorySizeRange::IsValid() const
{
    return maximum == 0 || maximum >= minimum;
}

bool FenixCategorySizeRange::Matches(std::uint64_t size) const
{
    return !enabled || (IsValid() && size >= minimum && (maximum == 0 || size <= maximum));
}

bool Fenix_ParseCategorySize(const std::wstring& text, std::uint64_t& value)
{
    const std::wstring number = Trim(text);
    if (number.empty())
        return false;
    std::uint64_t parsed = 0;
    for (wchar_t ch : number) {
        if (ch < L'0' || ch > L'9')
            return false;
        const auto digit = static_cast<std::uint64_t>(ch - L'0');
        if (parsed > ((std::numeric_limits<std::uint64_t>::max)() - digit) / 10)
            return false;
        parsed = parsed * 10 + digit;
    }
    value = parsed;
    return true;
}
