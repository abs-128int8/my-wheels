#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <netinet/in.h>
#include <netinet/tcp.h>

namespace mywheels::mctools {
  class TCPSocketClient {
  private:
    int _socketFileDescriptor;
    struct sockaddr_in _localAddress;
    struct sockaddr_in _remoteAddress;
    std::uint16_t _sourcePort = 61000;
    std::uint16_t _destinationPort;

    enum class TCPState {
      TCP_ESTABLISHED,
      TCP_SYN_SENT,
      TCP_SYN_RECV,
      TCP_FIN_WAIT1,
      TCP_FIN_WAIT2,
      TCP_TIME_WAIT,
      TCP_CLOSE,
      TCP_CLOSE_WAIT,
      TCP_LAST_ACK,
      TCP_LISTEN,
      TCP_CLOSING,
      TCP_NEW_SYN_RECV,

      TCP_MAX_STATES
    } _tcpState;

    struct pseudoIpHeader {
      struct in_addr sourceAddress;
      struct in_addr destAddress;
      uint8_t padding;
      uint8_t protocol;
      uint16_t tcpLength;
    };

  public:
    TCPSocketClient(const std::string &host, const std::string &port);
    ~TCPSocketClient();

    ssize_t sendData(const std::vector<std::uint8_t> &data);
    std::vector<std::uint8_t> receiveData();
  };
} // namespace mywheels::mctools