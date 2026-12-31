// eMule Fenix - GPL-2.0-or-later. Modern adapter feedback inspired by Xtreme NAFC.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixBandwidthController.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <algorithm>
#include <cmath>

bool Fenix_ReadAdapterUpload(FenixAdapterSample& sample)
{
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR)
        return false;
    // This asks the local routing table only. It performs no DNS lookup or I/O.
    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_addr.s_addr = htonl(0x01010101u);
    DWORD routedIndex = 0;
    GetBestInterfaceEx(reinterpret_cast<sockaddr*>(&destination), &routedIndex);
    const MIB_IF_ROW2* selected = nullptr;
    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const auto& row = table->Table[i];
        if (row.OperStatus != IfOperStatusUp
            || !row.InterfaceAndOperStatusFlags.HardwareInterface
            || row.InterfaceAndOperStatusFlags.FilterInterface
            || row.InterfaceAndOperStatusFlags.NotMediaConnected
            || row.Type == IF_TYPE_SOFTWARE_LOOPBACK)
            continue;
        if (!selected || row.InterfaceIndex == routedIndex
            || (selected->InterfaceIndex != routedIndex && row.OutOctets > selected->OutOctets))
            selected = &row;
    }
    if (selected) {
        sample.adapterId = selected->InterfaceLuid.Value;
        sample.transmittedBytes = selected->OutOctets;
    }
    const bool found = selected != nullptr;
    FreeMibTable(table);
    return found;
}

void FenixBandwidthController::Reset()
{
    m_initialized = false;
    m_reservedRate = 0;
    m_limit = 0;
}

uint32_t FenixBandwidthController::ReservedBytesPerSecond() const
{
    return static_cast<uint32_t>((std::min)(m_reservedRate, static_cast<double>(UINT32_MAX)));
}

uint32_t FenixBandwidthController::Update(uint32_t tick, const FenixAdapterSample& adapter,
    uint64_t appSentBytes, uint32_t configuredCapBytesPerSecond,
    uint32_t lineCapacityBytesPerSecond)
{
    const uint32_t elapsed = tick - m_tick; // unsigned subtraction handles GetTickCount wrap.
    if (!m_initialized || configuredCapBytesPerSecond != m_cap || lineCapacityBytesPerSecond != m_line
        || adapter.adapterId == 0 || adapter.adapterId != m_adapter.adapterId
        || adapter.transmittedBytes < m_adapter.transmittedBytes || appSentBytes < m_appBytes
        || elapsed > 30000 || configuredCapBytesPerSecond == 0) {
        m_initialized = adapter.adapterId != 0 && configuredCapBytesPerSecond != 0;
        m_tick = tick;
        m_adapter = adapter;
        m_appBytes = appSentBytes;
        m_cap = configuredCapBytesPerSecond;
        m_line = lineCapacityBytesPerSecond;
        m_reservedRate = 0;
        m_limit = configuredCapBytesPerSecond;
        return m_limit;
    }
    if (elapsed < 250)
        return m_limit;
    const uint64_t adapterDelta = adapter.transmittedBytes - m_adapter.transmittedBytes;
    const uint64_t appDelta = appSentBytes - m_appBytes;
    const uint64_t outsideDelta = adapterDelta > appDelta ? adapterDelta - appDelta : 0;
    const double outsideRate = static_cast<double>(outsideDelta) * 1000.0 / elapsed;
    // Reserve new external traffic immediately; release the reservation over
    // about five seconds to avoid an oscillating limit and slot churn.
    if (outsideRate >= m_reservedRate)
        m_reservedRate = outsideRate;
    else {
        const double retained = std::exp(-static_cast<double>(elapsed) / 5000.0);
        m_reservedRate = retained * m_reservedRate + (1.0 - retained) * outsideRate;
    }
    if (m_line == 0)
        m_limit = m_cap;
    else {
        const double line = static_cast<double>((std::max)(m_line, m_cap));
        m_reservedRate = (std::min)(m_reservedRate, line);
        // Never starve the user's own uploads: keep at least a quarter of the cap.
        const uint32_t minimum = (std::min)(m_cap, (std::max)(uint32_t(1024), m_cap / 4));
        const double available = (std::min)(static_cast<double>(m_cap), line - m_reservedRate);
        m_limit = (std::max)(minimum, static_cast<uint32_t>(available));
    }
    m_tick = tick;
    m_adapter = adapter;
    m_appBytes = appSentBytes;
    return m_limit;
}
