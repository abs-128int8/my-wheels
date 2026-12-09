#include <iostream>
#include <unistd.h>
#include <string.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <stdexcept>
#include "mctools/TCPSocketClient.hpp"
#include "mctools/Utils.hpp"

namespace mywheels::mctools {
  TCPSocketClient::TCPSocketClient(const std::string &host, const std::string &port) {
    _socketFileDescriptor = socket(AF_INET, SOCK_RAW, IPPROTO_TCP);
    if (_socketFileDescriptor < 0) {
      throw std::runtime_error("socket() failed");
    }

    struct addrinfo hints{};
    struct addrinfo *results = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &results) != 0) {
      close(_socketFileDescriptor);
      throw std::runtime_error("getaddrinfo() failed");
    }

    if (connect(_socketFileDescriptor, results->ai_addr, results->ai_addrlen) < 0) {
      close(_socketFileDescriptor);
      freeaddrinfo(results);
      throw std::runtime_error("connect() failed");
    }

    _remoteAddress = *reinterpret_cast<struct sockaddr_in *>(results->ai_addr);
    freeaddrinfo(results);

    socklen_t len = sizeof(_localAddress);
    if (getsockname(_socketFileDescriptor, reinterpret_cast<struct sockaddr *>(&_localAddress), &len) < 0) {
      close(_socketFileDescriptor);
      throw std::runtime_error("getsockname() failed");
    }

    struct tcphdr tcpHeader{};
    struct pseudoIpHeader pseudoIpHeader{};

    _tcpState = TCPState::TCP_CLOSE;
    pseudoIpHeader.sourceAddress = _localAddress.sin_addr;
    pseudoIpHeader.destAddress = _remoteAddress.sin_addr;
    pseudoIpHeader.protocol = IPPROTO_TCP;
    tcpHeader.source = htons(_sourcePort);
    tcpHeader.dest = _remoteAddress.sin_port;

    // Send SYN packet
    pseudoIpHeader.tcpLength = htons(6 * 4);
    tcpHeader.seq = 0;
    tcpHeader.ack_seq = 0;
    tcpHeader.doff = 6;
    tcpHeader.syn = 1;
    tcpHeader.window = htons(1460 * 2);
    std::vector<std::uint8_t> tcpOptions = {0x02, 0x04, 0x05, 0xb4};

    std::vector<std::uint8_t> pseudoPacket;
    pseudoPacket.reserve(sizeof(struct pseudoIpHeader) + sizeof(struct tcphdr) + tcpOptions.size());
    pseudoPacket.insert(pseudoPacket.end(), reinterpret_cast<const std::uint8_t *>(&pseudoIpHeader),
                        reinterpret_cast<const std::uint8_t *>(&pseudoIpHeader) + sizeof(struct pseudoIpHeader));
    pseudoPacket.insert(pseudoPacket.end(), reinterpret_cast<const std::uint8_t *>(&tcpHeader),
                        reinterpret_cast<const std::uint8_t *>(&tcpHeader) + sizeof(struct tcphdr));
    pseudoPacket.insert(pseudoPacket.end(), tcpOptions.begin(), tcpOptions.end());

    tcpHeader.check = Utils::calculateChecksum(pseudoPacket);

    std::vector<std::uint8_t> packet;
    packet.reserve(sizeof(struct tcphdr) + tcpOptions.size());
    packet.insert(packet.end(), reinterpret_cast<const std::uint8_t *>(&tcpHeader),
                  reinterpret_cast<const std::uint8_t *>(&tcpHeader) + sizeof(struct tcphdr));
    packet.insert(packet.end(), tcpOptions.begin(), tcpOptions.end());

    // Utils::printHex(packet);

    send(_socketFileDescriptor, packet.data(), packet.size(), 0);
    while (true) {
      Utils::printHex(receiveData());
    }
  }

  TCPSocketClient::~TCPSocketClient() {
    // if (_socketFileDescriptor >= 0) {
    //   close(_socketFileDescriptor);
    // }
  }

  ssize_t TCPSocketClient::sendData(const std::vector<std::uint8_t> &data) {
    // UDP Header
    // struct udphdr udpHeader{};
    // udpHeader.source = 0;
    // udpHeader.dest = _remoteAddress.sin_port;
    // udpHeader.len = htons(sizeof(struct udphdr) + data.size());
    // udpHeader.check = 0;

    // Pseudo IP Header
    struct pseudoIpHeader {
      struct in_addr sourceAddress;
      struct in_addr destAddress;
      uint8_t padding;
      uint8_t protocol;
      uint16_t udpLength;
    } pseudoIpHeader{};
    pseudoIpHeader.sourceAddress = _localAddress.sin_addr;
    pseudoIpHeader.destAddress = _remoteAddress.sin_addr;
    pseudoIpHeader.padding = 0;
    pseudoIpHeader.protocol = IPPROTO_UDP;
    // pseudoIpHeader.udpLength = udpHeader.len;

    // std::vector<std::uint8_t> pseudoPacket(sizeof(struct pseudoIpHeader) + sizeof(struct udphdr) + data.size());
    // memcpy(pseudoPacket.data(), &pseudoIpHeader, sizeof(struct pseudoIpHeader));
    // memcpy(pseudoPacket.data() + sizeof(struct pseudoIpHeader), &udpHeader, sizeof(struct udphdr));
    // memcpy(pseudoPacket.data() + sizeof(struct pseudoIpHeader) + sizeof(struct udphdr), data.data(), data.size());
    // udpHeader.check = Utils::calculateChecksum(pseudoPacket);

    // std::vector<std::uint8_t> packet(sizeof(struct udphdr) + data.size());
    // memcpy(packet.data(), &udpHeader, sizeof(struct udphdr));
    // memcpy(packet.data() + sizeof(struct udphdr), data.data(), data.size());
    // return send(_socketFileDescriptor, packet.data(), packet.size(), 0);
    return 0;
  }

  std::vector<std::uint8_t> TCPSocketClient::receiveData() {
    std::vector<std::uint8_t> buffer(65536);
    ssize_t bytesRead = 0;
    while (true) {
      bytesRead = recv(_socketFileDescriptor, buffer.data(), buffer.size(), 0);
      if (bytesRead < 0) {
        throw std::runtime_error("recv() failed");
      }

      auto *ipHeader = reinterpret_cast<struct iphdr *>(buffer.data());
      if (ipHeader->protocol != IPPROTO_TCP) {
        continue;
      }

      auto ipHeaderLength = ipHeader->ihl * 4;
      auto *tcpHeader = reinterpret_cast<struct tcphdr *>(buffer.data() + ipHeaderLength);
      if (tcpHeader->source != _remoteAddress.sin_port || tcpHeader->dest != htons(_sourcePort)) {
        continue;
      }
      break;
    }
    buffer.resize(bytesRead);
    return buffer;
  }
} // namespace mywheels::mctools