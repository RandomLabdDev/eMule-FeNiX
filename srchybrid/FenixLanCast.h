// eMule Fenix - GPL-2.0-or-later. LanCast wire format by moosetea/Sivka.
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

struct FenixLanInterface {
    uint32_t address = 0; // inet_addr/Windows network-order representation
    uint32_t mask = 0;
};
struct FenixLanPeer {
    uint32_t address = 0;
    uint16_t tcpPort = 0;
    std::array<uint8_t, 16> hash{};
};
namespace FenixLanProtocol {
using Datagram = std::array<uint8_t, 24>;
bool IsPrivateAddress(uint32_t networkAddress);
Datagram Encode(uint32_t networkAddress, uint16_t tcpPort, const std::array<uint8_t,16>& hash);
bool Decode(const uint8_t* packet, size_t length, uint32_t udpSender,
    const std::vector<FenixLanInterface>& localInterfaces, FenixLanPeer& peer);
}

class FenixLanCast {
public:
    FenixLanCast();
    ~FenixLanCast();
    FenixLanCast(const FenixLanCast&) = delete;
    FenixLanCast& operator=(const FenixLanCast&) = delete;
    // Main-thread periodic tick. Off closes sockets immediately. Uses the
    // historical multicast group 224.0.0.1/5000 with TTL=1 and no loopback.
    void Tick(bool enabled, uint16_t tcpPort, uint32_t now,
        const std::vector<std::array<uint8_t,16>>& sharedHashes,
        std::vector<FenixLanPeer>& discovered);
    void Stop();
    bool IsStarted() const;
    bool NeedsHashSnapshot(uint32_t now) const;
    uint32_t LastSocketError() const;
private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
