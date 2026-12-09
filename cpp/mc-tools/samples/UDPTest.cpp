#include <iostream>
#include <sys/socket.h>
#include <iomanip>
#include "mctools/SocketClient.hpp"
#include "mctools/DataWriter.hpp"
#include "mctools/DataReader.hpp"
#include "mctools/UDPSocketClient.hpp"
#include "mctools/Utils.hpp"

using namespace mywheels::mctools;

int main() {
  std::string host = "raspberrypi.local";
  std::string port = "25565";

  // Handshake
  DataWriter dataWriter;
  dataWriter.writeInt16(0xFEFD); // Magic
  dataWriter.writeInt8(0x09);    // Type
  dataWriter.writeInt32(0);      // Session ID
  auto data = dataWriter.getData();
  std::cout << "Handshake Data: " << std::endl;
  Utils::printHex(data);

  UDPSocketClient udpSocketClient(host, port);
  udpSocketClient.sendData(data);
  auto udpResponse = udpSocketClient.receiveData();
  Utils::printHex(udpResponse);

  return 0;
}