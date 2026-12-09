#include <string.h>
#include <netdb.h>
#include <unistd.h>
#include <stdexcept>
#include "mctools/SocketClient.hpp"
#include "mctools/DataReader.hpp"
#include "mctools/UDPSocketClient.hpp"

namespace mywheels::mctools {
  SocketClient::SocketClient(const std::string &nodeName, const std::string &serviceName, Protocol protocol) :
    _protocol(protocol) {
    switch (protocol) {
    case Protocol::JavaEdition:
      _socketType = SOCK_STREAM;
      break;
    case Protocol::Query:
      _socketType = SOCK_DGRAM;
      break;
    default:
      throw std::invalid_argument("Unsupported protocol");
    }

    struct addrinfo hints;
    struct addrinfo *results;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = _socketType;

    if (getaddrinfo(nodeName.c_str(), serviceName.c_str(), &hints, &results) != 0) {
      throw std::runtime_error("getaddrinfo() failed");
    }

    _socketFileDescriptor = socket(results->ai_family, results->ai_socktype, results->ai_protocol);

    if (_socketFileDescriptor < 0) {
      freeaddrinfo(results);
      throw std::runtime_error("socket() failed");
    }

    if (connect(_socketFileDescriptor, results->ai_addr, results->ai_addrlen) < 0) {
      close(_socketFileDescriptor);
      freeaddrinfo(results);
      throw std::runtime_error("connect() failed");
    }

    freeaddrinfo(results);
  }

  SocketClient::~SocketClient() {
    if (_socketFileDescriptor >= 0) {
      close(_socketFileDescriptor);
    }
  }

  ssize_t SocketClient::sendData(const std::vector<std::uint8_t> &data) {
    ssize_t result = send(_socketFileDescriptor, data.data(), data.size(), 0);
    if (result < 0) {
      throw std::runtime_error("send() failed");
    }
    return result;
  }

  std::uint32_t SocketClient::readVarInt(const std::uint8_t *data, std::size_t length) {
    static constexpr std::uint32_t SEGMENT_BITS = 0x7F;
    static constexpr std::uint32_t CONTINUE_BIT = 0x80;

    std::uint32_t value = 0;
    std::size_t offset = 0;

    for (int position = 0; position < 32; position += 7) {
      if (offset >= length) {
        throw std::runtime_error("Unexpected end of buffer");
      }

      std::uint8_t currentByte = data[offset++];

      value |= (currentByte & SEGMENT_BITS) << position;

      if ((currentByte & CONTINUE_BIT) == 0) {
        return value;
      }
    }

    throw std::runtime_error("VarInt too large");
  }

  ssize_t SocketClient::receiveData(std::vector<std::uint8_t> &data) {
    data.clear();
    if (_protocol == Protocol::JavaEdition) {
      return receiveDataJE(data);
    } else if (_protocol == Protocol::Query) {
      return receiveDataQuery(data);
    } else {
      throw std::runtime_error("Unsupported protocol");
    }
  }

  ssize_t SocketClient::receiveDataJE(std::vector<std::uint8_t> &data) {
    std::vector<std::uint8_t> buffer(4096);
    ssize_t totalReceived = 0;
    ssize_t result = recv(_socketFileDescriptor, buffer.data(), buffer.size(), 0);
    if (result < 0) {
      throw std::runtime_error("recv() failed");
    }

    DataReader packetReader(buffer);
    auto packetLength = packetReader.readVarInt();
    data.insert(data.end(), buffer.begin(), buffer.begin() + result);
    totalReceived += result;

    while (totalReceived < packetLength) {
      result = recv(_socketFileDescriptor, buffer.data(), buffer.size(), 0);
      if (result <= 0) {
        throw std::runtime_error("recv() failed or connection closed");
      }
      data.insert(data.end(), buffer.begin(), buffer.begin() + result);
      totalReceived += result;
    }

    return totalReceived;
  }

  ssize_t SocketClient::receiveDataQuery(std::vector<std::uint8_t> &data) {
    std::vector<std::uint8_t> buffer(4096);
    ssize_t result = recv(_socketFileDescriptor, buffer.data(), buffer.size(), 0);
    if (result < 0) {
      throw std::runtime_error("recv() failed");
    }
    data.insert(data.end(), buffer.begin(), buffer.begin() + result);
    return result;
  }
} // namespace mywheels::mctools