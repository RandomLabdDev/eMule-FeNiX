// eMule Fenix - GPL-2.0-or-later.
// Xman credit formula from eMule Xtreme 8.1, adapted to safe 64-bit arithmetic.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixCreditRatio.h"
#include <cmath>

float Fenix_XtremeCreditRatio(const FenixCreditSample& sample)
{
    const uint64_t penaltyUpload = 8388608; // Original PENALTY_UPSIZE: 8 MiB.
    if (sample.secureIdentityRejected)
        return 0.8f;

    const uint64_t sessionDebt = sample.sessionUploaded > sample.sessionDownloaded
        ? sample.sessionUploaded - sample.sessionDownloaded : 0;
    double bonus = 0;
    if (sample.downloadedTotal < 1650000) {
        if (sessionDebt > 2 * penaltyUpload) bonus = -0.2;
        else if (sessionDebt > penaltyUpload) bonus = -0.1;
        return static_cast<float>(1.0 + bonus);
    }

    const double downloaded = static_cast<double>(sample.downloadedTotal);
    const double uploaded = static_cast<double>(sample.uploadedTotal);
    if (sample.downloadedTotal >= sample.uploadedTotal) {
        const uint64_t difference = sample.downloadedTotal - sample.uploadedTotal;
        bonus = static_cast<double>(difference) / 10485760.0
            - 1.5 / (downloaded / 10485760.0);
        if (bonus < 0) bonus = 0;
    } else {
        const uint64_t difference = sample.uploadedTotal - sample.downloadedTotal;
        if (difference > 2 * penaltyUpload && sessionDebt > 2 * penaltyUpload) bonus = -0.2;
        else if (difference > penaltyUpload && sessionDebt > penaltyUpload) bonus = -0.1;
    }

    double result = sample.uploadedTotal == 0 ? 10.0 : 2.0 * downloaded / uploaded;
    const double trunk = sample.downloadedTotal < 9646899
        ? static_cast<double>(sample.downloadedTotal - 1048576) / 8598323.0 * 2.34 + 1.0
        : std::sqrt(2.0 + downloaded / 1048576.0);
    if (result > 10.0) {
        result = 10.0;
        bonus = 0;
    } else {
        result += bonus;
    }
    if (result > 10.0) {
        bonus -= result - 10.0;
        result = 10.0;
    }
    if (result > trunk) {
        result = trunk;
        bonus = 0;
    }
    if (result < 1.0)
        return static_cast<float>(1.0 + bonus);
    if (result > 10.0)
        return 10.0f;
    return static_cast<float>(result);
}
