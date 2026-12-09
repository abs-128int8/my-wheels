#pragma once

#include <cstdint>
#include <vector>
#include <sys/types.h>

namespace mywheels::mctools {
  enum class Protocol {
    JavaEdition,
    Query
  };

  class SocketClient {
  private:
    int _socketFileDescriptor = -1;
    int _socketType;
    Protocol _protocol;

    std::uint32_t readVarInt(const std::uint8_t *data, std::size_t length);
    ssize_t receiveDataJE(std::vector<std::uint8_t> &data);
    ssize_t receiveDataQuery(std::vector<std::uint8_t> &data);

  public:
    SocketClient(const std::string &nodeName, const std::string &serviceName, Protocol protocol);
    ~SocketClient();

    ssize_t sendData(const std::vector<std::uint8_t> &data);
    ssize_t receiveData(std::vector<std::uint8_t> &data);
  };
} // namespace mywheels::mctools