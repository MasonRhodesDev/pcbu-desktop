#include "UDPBroadcaster.h"

#include "Packets.h"
#include "platform/NetworkHelper.h"
#include "storage/AppSettings.h"

#include <algorithm>
#include <boost/asio.hpp>
#include <memory>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <tuple>

constexpr int INTERVAL_SECS = 2;

namespace {
bool isVirtualInterface(const std::string &ifName) {
  return ifName.starts_with("vir") || ifName.starts_with("docker") || ifName.starts_with("ham") || ifName.starts_with("bridge") || ifName.starts_with("br-") ||
         ifName.starts_with("veth");
}

bool isBindableInterface(const NetworkInterface &netIf) {
  return !netIf.ipAddress.empty() && !isVirtualInterface(netIf.ifName) && !netIf.ipAddress.starts_with("169.254.");
}

bool shouldUseInterface(const NetworkInterface &netIf, const PCBUAppStorage &settings) {
  if(!isBindableInterface(netIf))
    return false;
  if(settings.serverIP != "auto")
    return netIf.ipAddress == settings.serverIP;
  if(settings.linuxBindMode == "selected" && !settings.linuxBindInterfaces.empty())
    return std::find(settings.linuxBindInterfaces.begin(), settings.linuxBindInterfaces.end(), netIf.ifName) != settings.linuxBindInterfaces.end();
  return true;
}
} // namespace

UDPBroadcaster::~UDPBroadcaster() {
  Stop();
}

void UDPBroadcaster::Start() {
  if(m_IsRunning.exchange(true))
    return;
  m_Thread = std::thread([this]() {
    boost::asio::io_context io_context;
    auto settings = AppSettings::Get();
    auto netIfs = NetworkHelper::GetLocalNetInterfaces();
    auto sockets = std::vector<std::pair<NetworkInterface, std::unique_ptr<boost::asio::ip::udp::socket>>>();
    for(const auto &netIf : netIfs) {
      if(!shouldUseInterface(netIf, settings))
        continue;

      try {
        auto socket = std::make_unique<boost::asio::ip::udp::socket>(io_context);
        socket->open(boost::asio::ip::udp::v4());
        socket->set_option(boost::asio::socket_base::broadcast(true));
        socket->bind(boost::asio::ip::udp::endpoint(boost::asio::ip::make_address_v4(netIf.ipAddress), 0));
        spdlog::debug("UDP broadcaster bound to interface '{}' ({})", netIf.ifName, netIf.ipAddress);
        sockets.emplace_back(netIf, std::move(socket));
      } catch(const std::exception &ex) {
        spdlog::warn("Failed binding UDP broadcaster to interface '{}' ({}): {}", netIf.ifName, netIf.ipAddress, ex.what());
      }
    }

    auto dataVec = std::vector<std::tuple<boost::asio::ip::udp::socket *, boost::asio::ip::udp::endpoint, nlohmann::json>>();
    for(const auto &[netIf, socket] : sockets) {
      for(const auto &device : m_Devices) {
        boost::asio::ip::udp::endpoint endpoint(boost::asio::ip::address_v4::broadcast(), device.devicePort);
        auto packet = PacketUDPBroadcast();
        packet.deviceId = device.deviceID;
        packet.pcbuIP = netIf.ipAddress;
        packet.pcbuPort = settings.unlockServerPort;
        packet.isManual = device.isManual;
        dataVec.emplace_back(socket.get(), endpoint, packet.ToJson());
      }
    }

    if(dataVec.empty()) {
      spdlog::warn("UDP broadcaster found no eligible network interfaces.");
      m_IsRunning.store(false);
      return;
    }

    spdlog::info("UDP broadcast started.");
    auto startTime = std::chrono::high_resolution_clock::now();
    while(m_IsRunning.load()) {
      auto diff = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::high_resolution_clock::now() - startTime).count();
      if(diff >= INTERVAL_SECS) {
        for(const auto &[socket, endpoint, data] : dataVec)
          socket->send_to(boost::asio::buffer(data.dump()), endpoint);
        startTime = std::chrono::high_resolution_clock::now();
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    spdlog::info("UDP broadcast stopped.");
  });
}

void UDPBroadcaster::Stop() {
  if(!m_IsRunning.load())
    return;
  m_IsRunning.store(false);
  if(m_Thread.joinable())
    m_Thread.join();
}

void UDPBroadcaster::AddDevice(const std::string &deviceID, uint16_t devicePort, bool isManual) {
  m_Devices.emplace_back(deviceID, devicePort, isManual);
}
