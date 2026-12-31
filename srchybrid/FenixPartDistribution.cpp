// eMule Fenix - GPL-2.0-or-later. Based on the HideOS idea of Slugfiller/MorphXT/ScarAngel.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixPartDistribution.h"
#include <algorithm>
#include <numeric>

bool Fenix_BuildHideOSMask(const std::vector<FenixPartSpread>& spread,
    std::vector<uint8_t>& advertised)
{
    advertised.assign(spread.size(), 1);
    std::vector<size_t> needed;
    std::vector<uint64_t> copies(spread.size(), 0);
    for (size_t i = 0; i < spread.size(); ++i) {
        if (spread[i].partLength == 0)
            return false;
        copies[i] = spread[i].preparedUploadBytes / spread[i].partLength;
        if (!spread[i].remoteHasPart)
            needed.push_back(i);
    }
    if (needed.size() <= 2)
        return false;
    std::stable_sort(needed.begin(), needed.end(), [&](size_t first, size_t second) {
        if (copies[first] != copies[second]) return copies[first] < copies[second];
        if (spread[first].availability != spread[second].availability)
            return spread[first].availability < spread[second].availability;
        return first < second;
    });
    const uint64_t leastCopies = copies[needed.front()];
    // The two least-distributed parts that this peer still needs are always
    // offered. Additional parts at the same minimum remain available as well.
    for (size_t order = 2; order < needed.size(); ++order) {
        const size_t part = needed[order];
        if (copies[part] > leastCopies) {
            advertised[part] = 0;
        }
    }
    uint32_t leastAvailability = UINT32_MAX, greatestAvailability = 0;
    for (const size_t part : needed) {
        leastAvailability = (std::min)(leastAvailability, spread[part].availability);
        greatestAvailability = (std::max)(greatestAvailability, spread[part].availability);
    }
    // If source frequencies actually distinguish rare parts, never hide the
    // rarest ones solely because this client has prepared them more often.
    if (leastAvailability < greatestAvailability)
        for (const size_t part : needed)
            if (spread[part].availability == leastAvailability)
                advertised[part] = 1;
    return std::find(advertised.begin(), advertised.end(), uint8_t(0)) != advertised.end();
}
