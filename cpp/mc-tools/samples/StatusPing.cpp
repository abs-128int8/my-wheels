#include <iostream>
#include <sys/socket.h>
#include <iomanip>
#include "mctools/SocketClient.hpp"
#include "mctools/DataWriter.hpp"
#include "mctools/DataReader.hpp"
#include "mctools/Utils.hpp"

using namespace mywheels::mctools;

int main() {
  std::string host = "raspberrypi.local";
  // std::string host = "mc.hypixel.net";
  std::string port = "25565";

  SocketClient socketClient(host, port, Protocol::JavaEdition);
  DataWriter dataWriter;
  dataWriter.writeVarInt(775);
  dataWriter.writeString(host);
  dataWriter.writeUint16(std::stoi(port));
  dataWriter.writeVarInt(1);
  auto data = dataWriter.getDataJE(0);
  Utils::printHex(data);
  socketClient.sendData(data);

  dataWriter.clear();

  // Status Request
  data = dataWriter.getDataJE(0);
  Utils::printHex(data);
  socketClient.sendData(data);

  // Status Response
  std::vector<std::uint8_t> response;
  socketClient.receiveData(response);
  Utils::printHex(response);
  DataReader packetReader(response);
  auto packetLength = packetReader.readVarInt();
  auto packetId = packetReader.readVarInt();
  auto jsonResponse = packetReader.readString();
  std::cout << "Packet Length: " << packetLength << std::endl;
  std::cout << "Packet ID: " << packetId << std::endl;
  std::cout << "JSON Response: " << jsonResponse << std::endl;

  // Ping Request
  dataWriter.clear();
  dataWriter.writeInt64(0x000000000014dc4c);
  data = dataWriter.getDataJE(1);
  Utils::printHex(data);
  socketClient.sendData(data);

  // Ping Response
  socketClient.receiveData(response);
  Utils::printHex(response);
  packetReader = DataReader(response);
  packetLength = packetReader.readVarInt();
  packetId = packetReader.readVarInt();
  auto pingResponse = packetReader.readInt64();
  std::cout << "Packet Length: " << packetLength << std::endl;
  std::cout << "Packet ID: " << packetId << std::endl;
  std::cout << "Ping Response: " << pingResponse << std::endl;

  return 0;
}