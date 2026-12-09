#include <vector>
#include <string>
#include <sys/socket.h>
#include "mctools/DataWriter.hpp"
#include "mctools/UDPSocketClient.hpp"
#include "mctools/Utils.hpp"

using namespace mywheels::mctools;

int main() {
  // int opt = 1;
  // setsockopt(_socketFileDescriptor, SOL_SOCKET, SO_BROADCAST, (void *)&opt, sizeof(opt));

  std::string host = "192.168.10.255";
  std::string port = "9";

  std::vector<std::uint8_t> sync = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  std::vector<std::uint8_t> mac = {0xC8, 0x7F, 0x54, 0x0A, 0x38, 0xE6};

  DataWriter dataWriter;
  dataWriter.write(sync);
  for (int i = 0; i < 16; ++i) {
    dataWriter.write(mac);
  }
  auto packet = dataWriter.getData();
  Utils::printHex(packet);

  UDPSocketClient udpSocketClient(host, port);
  udpSocketClient.sendData(packet);

  return 0;
}