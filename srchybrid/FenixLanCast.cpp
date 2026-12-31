// eMule Fenix - GPL-2.0-or-later. Modern implementation of the moosetea/Sivka
// LanCast datagram format; no legacy optimizer, MFC timer or queue dependencies.
#ifndef FENIX_MOD_STANDALONE
#include "stdafx.h"
#endif
#include "FenixLanCast.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <algorithm>
#include <cstring>

namespace FenixLanProtocol {
bool IsPrivateAddress(uint32_t address)
{
    const unsigned first = address & 0xFF;
    const unsigned second = (address >> 8) & 0xFF;
    return first == 10 || (first == 172 && second >= 16 && second <= 31)
        || (first == 192 && second == 168) || (first == 169 && second == 254);
}

Datagram Encode(uint32_t address, uint16_t tcpPort, const std::array<uint8_t,16>& hash)
{
    Datagram packet{};
    packet[0] = 0xC6; // OP_LANCASTPROT
    packet[1] = 0x01; // OP_HASH
    for (unsigned i = 0; i < 4; ++i)
        packet[2 + i] = static_cast<uint8_t>(address >> (8 * i));
    packet[6] = static_cast<uint8_t>(tcpPort);
    packet[7] = static_cast<uint8_t>(tcpPort >> 8);
    std::copy(hash.begin(), hash.end(), packet.begin() + 8);
    return packet;
}

bool Decode(const uint8_t* packet, size_t length, uint32_t sender,
    const std::vector<FenixLanInterface>& interfaces, FenixLanPeer& peer)
{
    if (!packet || length != 24 || packet[0] != 0xC6 || packet[1] != 0x01
        || !IsPrivateAddress(sender))
        return false;
    FenixLanPeer parsed;
    for (unsigned i = 0; i < 4; ++i)
        parsed.address |= static_cast<uint32_t>(packet[2 + i]) << (8 * i);
    parsed.tcpPort = static_cast<uint16_t>(packet[6] | (packet[7] << 8));
    if (parsed.address != sender || parsed.tcpPort == 0)
        return false; // Never turn a spoofed multicast offer into an external connection.
    bool localSubnet = false;
    for (const auto& local : interfaces) {
        if (sender == local.address)
            return false;
        if (local.mask != 0 && local.mask != UINT32_MAX
            && (sender & local.mask) == (local.address & local.mask)
            && sender != (local.address & local.mask)
            && sender != (local.address | ~local.mask))
            localSubnet = true;
    }
    if (!localSubnet)
        return false;
    std::copy(packet + 8, packet + 24, parsed.hash.begin());
    if (std::all_of(parsed.hash.begin(), parsed.hash.end(), [](uint8_t byte) { return byte == 0; }))
        return false;
    peer = parsed;
    return true;
}
}

struct FenixLanCast::Impl {
    SOCKET receiver = INVALID_SOCKET;
    SOCKET sender = INVALID_SOCKET;
    std::vector<FenixLanInterface> interfaces;
    uint32_t error = 0;
    uint32_t lastAttempt = 0;
    uint32_t lastAnnounce = 0;
    bool attempted = false;
    size_t nextHash = 0;

    bool FindInterfaces() {
        ULONG bytes = 16384;
        std::vector<uint8_t> storage(bytes);
        auto* adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.data());
        ULONG result = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST
            | GAA_FLAG_SKIP_DNS_SERVER, nullptr, adapters, &bytes);
        if (result == ERROR_BUFFER_OVERFLOW && bytes <= 4 * 1024 * 1024) {
            storage.resize(bytes);
            adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.data());
            result = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST
                | GAA_FLAG_SKIP_DNS_SERVER, nullptr, adapters, &bytes);
        }
        if (result != NO_ERROR) { error = result; return false; }
        // Esta compilacion apunta a XP: IP_ADAPTER_UNICAST_ADDRESS no tiene
        // OnLinkPrefixLength, asi que la mascara sale de la tabla IPv4.
        std::vector<uint8_t> ipStorage(sizeof(MIB_IPADDRTABLE) + 64 * sizeof(MIB_IPADDRROW));
        ULONG ipBytes = static_cast<ULONG>(ipStorage.size());
        if (GetIpAddrTable(reinterpret_cast<MIB_IPADDRTABLE*>(ipStorage.data()), &ipBytes, FALSE) == ERROR_INSUFFICIENT_BUFFER
            && ipBytes <= 4 * 1024 * 1024) {
            ipStorage.resize(ipBytes);
            if (GetIpAddrTable(reinterpret_cast<MIB_IPADDRTABLE*>(ipStorage.data()), &ipBytes, FALSE) != NO_ERROR)
                ipStorage.clear();
        }
        const MIB_IPADDRTABLE* ipTable = ipStorage.empty() ? nullptr : reinterpret_cast<const MIB_IPADDRTABLE*>(ipStorage.data());
        auto maskFor = [ipTable](uint32_t address) -> uint32_t {
            if (ipTable)
                for (DWORD i = 0; i < ipTable->dwNumEntries; ++i)
                    if (ipTable->table[i].dwAddr == address)
                        return ipTable->table[i].dwMask;
            return 0;
        };
        for (auto* adapter = adapters; adapter; adapter = adapter->Next) {
            if (adapter->OperStatus != IfOperStatusUp
                || (adapter->IfType != IF_TYPE_ETHERNET_CSMACD && adapter->IfType != IF_TYPE_IEEE80211))
                continue;
            for (auto* unicast = adapter->FirstUnicastAddress; unicast; unicast = unicast->Next) {
                if (unicast->Address.lpSockaddr->sa_family != AF_INET)
                    continue;
                const uint32_t address = reinterpret_cast<sockaddr_in*>(unicast->Address.lpSockaddr)->sin_addr.s_addr;
                const uint32_t mask = maskFor(address);
                const uint32_t hostMask = ntohl(mask);
                if (hostMask == 0 || (hostMask & 0x3u) != 0) // sin mascara, /31 o /32
                    continue;
                if (!FenixLanProtocol::IsPrivateAddress(address))
                    continue;
                FenixLanInterface local;
                local.address = address;
                local.mask = mask;
                if (interfaces.size() < 64)
                    interfaces.push_back(local);
            }
        }
        if (interfaces.empty()) error = ERROR_NOT_FOUND;
        return !interfaces.empty();
    }

    void Close() {
        if (receiver != INVALID_SOCKET) closesocket(receiver);
        if (sender != INVALID_SOCKET) closesocket(sender);
        receiver = sender = INVALID_SOCKET;
        interfaces.clear();
        nextHash = 0;
    }

    bool Start(uint32_t now) {
        Close();
        attempted = true; lastAttempt = now; error = 0;
        if (!FindInterfaces()) { Close(); return false; }
        receiver = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        sender = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (receiver == INVALID_SOCKET || sender == INVALID_SOCKET) {
            error = WSAGetLastError(); Close(); return false;
        }
        BOOL reuse = TRUE;
        if (setsockopt(receiver, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof reuse)) {
            error = WSAGetLastError(); Close(); return false;
        }
        sockaddr_in bindAddress{};
        bindAddress.sin_family = AF_INET; bindAddress.sin_port = htons(5000);
        if (bind(receiver, reinterpret_cast<sockaddr*>(&bindAddress), sizeof bindAddress)) {
            error = WSAGetLastError(); Close(); return false;
        }
        u_long nonblocking = 1;
        if (ioctlsocket(receiver, FIONBIO, &nonblocking) || ioctlsocket(sender, FIONBIO, &nonblocking)) {
            error = WSAGetLastError(); Close(); return false;
        }
        const DWORD ttl = 1, noLoop = 0;
        if (setsockopt(sender, IPPROTO_IP, IP_MULTICAST_TTL, reinterpret_cast<const char*>(&ttl), sizeof ttl)
            || setsockopt(sender, IPPROTO_IP, IP_MULTICAST_LOOP, reinterpret_cast<const char*>(&noLoop), sizeof noLoop)) {
            error = WSAGetLastError(); Close(); return false;
        }
        ip_mreq membership{};
        membership.imr_multiaddr.s_addr = htonl(0xE0000001u);
        interfaces.erase(std::remove_if(interfaces.begin(), interfaces.end(), [&](const FenixLanInterface& local) {
            membership.imr_interface.s_addr = local.address;
            return setsockopt(receiver, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                reinterpret_cast<const char*>(&membership), sizeof membership) != 0;
        }), interfaces.end());
        if (interfaces.empty()) { error = WSAGetLastError(); Close(); return false; }
        lastAnnounce = now - 15000; // First announcement at the first enabled tick.
        return true;
    }

    void Receive(std::vector<FenixLanPeer>& discovered) {
        for (unsigned i = 0; i < 64; ++i) {
            uint8_t packet[64]; sockaddr_in origin{}; int originLength = sizeof origin;
            const int length = recvfrom(receiver, reinterpret_cast<char*>(packet), sizeof packet, 0,
                reinterpret_cast<sockaddr*>(&origin), &originLength);
            if (length == SOCKET_ERROR) {
                const int code = WSAGetLastError();
                if (code == WSAEWOULDBLOCK) return;
                if (code == WSAEMSGSIZE) continue;
                error = code; Close(); return;
            }
            FenixLanPeer peer;
            if (FenixLanProtocol::Decode(packet, length, origin.sin_addr.s_addr, interfaces, peer))
                discovered.push_back(peer);
        }
    }

    void Announce(uint16_t tcpPort, uint32_t now, const std::vector<std::array<uint8_t,16>>& hashes) {
        if (tcpPort == 0 || hashes.empty() || now - lastAnnounce < 15000)
            return;
        lastAnnounce = now;
        sockaddr_in group{}; group.sin_family = AF_INET; group.sin_port = htons(5000);
        group.sin_addr.s_addr = htonl(0xE0000001u);
        const size_t count = (std::min)(size_t(32), hashes.size());
        for (const auto& local : interfaces) {
            if (setsockopt(sender, IPPROTO_IP, IP_MULTICAST_IF,
                reinterpret_cast<const char*>(&local.address), sizeof local.address)) {
                error = WSAGetLastError(); continue;
            }
            for (size_t i = 0; i < count; ++i) {
                const auto& hash = hashes[(nextHash + i) % hashes.size()];
                const auto packet = FenixLanProtocol::Encode(local.address, tcpPort, hash);
                if (sendto(sender, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), 0,
                    reinterpret_cast<sockaddr*>(&group), sizeof group) == SOCKET_ERROR)
                    error = WSAGetLastError();
            }
        }
        nextHash = (nextHash + count) % hashes.size();
    }
};

FenixLanCast::FenixLanCast() : m_impl(new Impl) {}
FenixLanCast::~FenixLanCast() { Stop(); }
void FenixLanCast::Stop() { m_impl->Close(); m_impl->attempted = false; }
bool FenixLanCast::IsStarted() const { return m_impl->receiver != INVALID_SOCKET; }
bool FenixLanCast::NeedsHashSnapshot(uint32_t now) const
{
    return IsStarted() ? now - m_impl->lastAnnounce >= 15000
        : !m_impl->attempted || now - m_impl->lastAttempt >= 30000;
}
uint32_t FenixLanCast::LastSocketError() const { return m_impl->error; }
void FenixLanCast::Tick(bool enabled, uint16_t tcpPort, uint32_t now,
    const std::vector<std::array<uint8_t,16>>& hashes, std::vector<FenixLanPeer>& discovered)
{
    if (!enabled) { Stop(); return; }
    if (!IsStarted()) {
        if (m_impl->attempted && now - m_impl->lastAttempt < 30000)
            return;
        if (!m_impl->Start(now))
            return;
    }
    m_impl->Receive(discovered);
    if (IsStarted()) m_impl->Announce(tcpPort, now, hashes);
}
