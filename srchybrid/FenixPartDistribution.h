// eMule Fenix - GPL-2.0-or-later. Hide Overshares / release part distribution.
#pragma once
#include <cstdint>
#include <vector>

struct FenixPartSpread {
    uint64_t partLength = 0;
    uint64_t preparedUploadBytes = 0;
    uint32_t availability = 0;
    bool remoteHasPart = false;
};

// Produce an advertised availability mask for a complete local file. Returns
// true only when it actually hides at least one overshared part. Whole copies
// above the least-distributed needed part are hidden, with at least two needed
// parts left visible. Unknown client status means all parts may be needed.
bool Fenix_BuildHideOSMask(const std::vector<FenixPartSpread>& spread,
    std::vector<uint8_t>& advertised);
