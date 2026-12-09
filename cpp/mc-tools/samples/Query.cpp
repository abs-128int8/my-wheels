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
  std::string port = "25565";

  // Handshake
  SocketClient socketClient(host, port, Protocol::Query);
  DataWriter dataWriterHandshake;
  dataWriterHandshake.writeInt16(0xFEFD); // Magic
  dataWriterHandshake.writeInt8(0x09);    // Type
  dataWriterHandshake.writeInt32(0);      // Session ID
  auto dataHandshake = dataWriterHandshake.getData();
  std::cout << "Handshake Packet: " << std::endl;
  Utils::printHex(dataHandshake);
  socketClient.sendData(dataHandshake);

  std::vector<std::uint8_t> responseHandshake;
  socketClient.receiveData(responseHandshake);
  std::cout << "Handshake Response: " << std::endl;
  Utils::printHex(responseHandshake);
  DataReader dataReaderHandshake(responseHandshake);
  auto type1 = dataReaderHandshake.readInt8();
  auto sessionID1 = dataReaderHandshake.readInt32();
  auto challengeToken1 = dataReaderHandshake.readCString();
  std::cout << "Type: " << static_cast<int>(type1) << std::endl;
  std::cout << "Session ID: " << sessionID1 << std::endl;
  std::cout << "Challenge Token: " << challengeToken1 << std::endl;

  // Basic Stat
  DataWriter dataWriterBasicStat;
  dataWriterBasicStat.clear();
  dataWriterBasicStat.writeInt16(0xFEFD);                     // Magic
  dataWriterBasicStat.writeInt8(0);                           // Type
  dataWriterBasicStat.writeInt32(0);                          // Session ID
  dataWriterBasicStat.writeInt32(std::stoi(challengeToken1)); // Challenge Token
  auto dataBasicStat = dataWriterBasicStat.getData();
  std::cout << "Basic Stat Packet: " << std::endl;
  Utils::printHex(dataBasicStat);
  socketClient.sendData(dataBasicStat);

  std::vector<std::uint8_t> responseBasicStat;
  socketClient.receiveData(responseBasicStat);
  std::cout << "Basic Stat Response: " << std::endl;
  Utils::printHex(responseBasicStat);
  DataReader dataReaderBasicStat(responseBasicStat);
  auto type2 = dataReaderBasicStat.readInt8();
  auto sessionID2 = dataReaderBasicStat.readInt32();
  auto MOTD2 = dataReaderBasicStat.readCString();
  auto gametype2 = dataReaderBasicStat.readCString();
  auto map2 = dataReaderBasicStat.readCString();
  auto numplayers2 = dataReaderBasicStat.readCString();
  auto maxplayers2 = dataReaderBasicStat.readCString();
  auto hostport2 = dataReaderBasicStat.readInt16LittleEndian();
  auto hostip2 = dataReaderBasicStat.readCString();
  std::cout << "Type: " << static_cast<int>(type2) << std::endl;
  std::cout << "Session ID: " << sessionID2 << std::endl;
  std::cout << "MOTD: " << MOTD2 << std::endl;
  std::cout << "Gametype: " << gametype2 << std::endl;
  std::cout << "Map: " << map2 << std::endl;
  std::cout << "NumPlayers: " << numplayers2 << std::endl;
  std::cout << "MaxPlayers: " << maxplayers2 << std::endl;
  std::cout << "HostPort: " << hostport2 << std::endl;
  std::cout << "HostIP: " << hostip2 << std::endl;

  // Full Stat
  DataWriter dataWriterFullStat;
  dataWriterFullStat.clear();
  dataWriterFullStat.writeInt16(0xFEFD);                     // Magic
  dataWriterFullStat.writeInt8(0);                           // Type
  dataWriterFullStat.writeInt32(0);                          // Session ID
  dataWriterFullStat.writeInt32(std::stoi(challengeToken1)); // Challenge Token
  dataWriterFullStat.writeInt32(0);                          // Padding
  auto dataFullStat = dataWriterFullStat.getData();
  std::cout << "Full Stat Packet: " << std::endl;
  Utils::printHex(dataFullStat);
  socketClient.sendData(dataFullStat);

  std::vector<std::uint8_t> responseFullStat;
  socketClient.receiveData(responseFullStat);
  std::cout << "Full Stat Response: " << std::endl;
  Utils::printHex(responseFullStat);
  DataReader dataReaderFullStat(responseFullStat);
  auto type3 = dataReaderFullStat.readInt8();
  auto sessionID3 = dataReaderFullStat.readInt32();
  auto padding13 = dataReaderFullStat.readBytes(11);
  // K, V section
  std::vector<std::pair<std::string, std::string>> kvsection3;
  while (true) {
    auto key = dataReaderFullStat.readCString();
    if (key == "") {
      break;
    }
    auto value = dataReaderFullStat.readCString();
    kvsection3.emplace_back(key, value);
  }
  auto padding23 = dataReaderFullStat.readBytes(10);
  // Player section
  std::vector<std::string> playersection3;
  while (true) {
    auto playername = dataReaderFullStat.readCString();
    if (playername == "") {
      break;
    }
    playersection3.emplace_back(playername);
  }
  std::cout << "Type: " << static_cast<int>(type3) << std::endl;
  std::cout << "Session ID: " << sessionID3 << std::endl;
  std::cout << "Padding: " << std::endl;
  Utils::printHex(padding13);
  std::cout << "K, V Section:" << std::endl;
  for (const auto &[key, value] : kvsection3) {
    std::cout << "  " << key << ": " << value << std::endl;
  }
  std::cout << "Padding: " << std::endl;
  Utils::printHex(padding23);
  std::cout << "Player Section:" << std::endl;
  for (const auto &playername : playersection3) {
    std::cout << "  " << playername << std::endl;
  }

  return 0;
}