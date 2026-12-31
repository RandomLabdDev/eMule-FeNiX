// eMule Fenix - GPL-2.0-or-later. Xman/Xtreme credit algorithm.
#pragma once
#include <cstdint>

struct FenixCreditSample {
    uint64_t downloadedTotal = 0; // Received from this peer, validated local credit data.
    uint64_t uploadedTotal = 0;   // Sent to this peer.
    uint64_t sessionUploaded = 0;
    uint64_t sessionDownloaded = 0;
    bool secureIdentityRejected = false;
};

// Port of Xtreme 8.1 CClientCredits::GetScoreRatio(CUpDownClient*).
// Only measured transfer history, current-session transfers and SecureIdent
// enter the formula. No nickname, mod string or community input exists.
float Fenix_XtremeCreditRatio(const FenixCreditSample& sample);
