#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <netinet/in.h>

namespace mywheels::mctools {
  class UDPSocketClient {
  private:
    int _socketFileDescriptor;
    struct sockaddr_in _localAddress;
    struct sockaddr_in _remoteAddress;

  public:
    UDPSocketClient(const std::string &host, const std::string &port);
    ~UDPSocketClient();

    ssize_t sendData(const std::vector<std::uint8_t> &data);
    std::vector<std::uint8_t> receiveData();
  };
} // namespace mywheels::mctools