#include <iostream>
#include <sys/socket.h>
#include <iomanip>
#include "mctools/SocketClient.hpp"
#include "mctools/DataWriter.hpp"
#include "mctools/DataReader.hpp"
#include "mctools/TCPSocketClient.hpp"
#include "mctools/Utils.hpp"

using namespace mywheels::mctools;

int main() {
  std::string host = "raspberrypi.local";
  // std::string host = "localhost";
  std::string port = "25565";

  // Handshake
  DataWriter dataWriter;
  dataWriter.writeInt16(0xFEFD); // Magic
  dataWriter.writeInt8(0x09);    // Type
  dataWriter.writeInt32(0);      // Session ID
  auto data = dataWriter.getDataJE(0);
  std::cout << "Handshake Data: " << std::endl;
  // Utils::printHex(data);
  Utils::printHex(data);

  TCPSocketClient tcpSocketClient(host, port);
  // tcpSocketClient.sendData(data);
  // auto tcpResponse = tcpSocketClient.receiveData();
  // Utils::printHex(tcpResponse);

  return 0;
}