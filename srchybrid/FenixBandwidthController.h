// eMule Fenix - GPL-2.0-or-later. See license.txt.
#pragma once
#include <cstdint>

struct FenixAdapterSample {
    uint64_t adapterId = 0;
    uint64_t transmittedBytes = 0;
};

// Read-only Windows physical-interface counters. No probe packets are sent.
bool Fenix_ReadAdapterUpload(FenixAdapterSample& sample);

class FenixBandwidthController {
public:
    // Values are bytes and bytes/second, not kB. appSentBytes must be cumulative
    // socket bytes including eMule control overhead, not downloaded/uploaded file size.
    // A cap of zero represents no configured capacity: no feedback is inferred
    // from the Ethernet link speed, which is not the WAN upload capacity.
    // External traffic is subtracted from the line capacity (never from the cap):
    // the cap only shrinks once the line itself is short. Capacity 0 = unknown.
    uint32_t Update(uint32_t tick, const FenixAdapterSample& adapter,
        uint64_t appSentBytes, uint32_t configuredCapBytesPerSecond,
        uint32_t lineCapacityBytesPerSecond);
    void Reset();
    uint32_t ReservedBytesPerSecond() const;
private:
    bool m_initialized = false;
    uint32_t m_tick = 0;
    uint32_t m_cap = 0;
    uint32_t m_line = 0;
    FenixAdapterSample m_adapter;
    uint64_t m_appBytes = 0;
    double m_reservedRate = 0;
    uint32_t m_limit = 0;
};
