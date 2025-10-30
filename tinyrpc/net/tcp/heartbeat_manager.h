#ifndef TINYRPC_NET_TCP_HEARTBEAT_MANAGER_H
#define TINYRPC_NET_TCP_HEARTBEAT_MANAGER_H

#include <memory>
#include <functional>
#include "tinyrpc/net/timer.h"
#include "tinyrpc/net/tinypb/tinypb_data.h"

namespace tinyrpc {

class TcpConnection;
class Reactor;

// Configuration for heartbeat
struct HeartbeatConfig {
  int64_t heartbeat_interval_ms {30000};  // Send heartbeat every 30 seconds
  int64_t heartbeat_timeout_ms {90000};   // Consider connection dead after 90 seconds without heartbeat
  bool enable_heartbeat {true};           // Enable/disable heartbeat
};

// Client-side heartbeat manager
// Responsible for sending heartbeat requests periodically
class ClientHeartbeatManager {
 public:
  typedef std::shared_ptr<ClientHeartbeatManager> ptr;

  ClientHeartbeatManager(TcpConnection* conn, Reactor* reactor, const HeartbeatConfig& config);
  ~ClientHeartbeatManager();

  // Start sending heartbeat
  void start();

  // Stop sending heartbeat
  void stop();

  // Check if heartbeat is enabled
  bool isEnabled() const { return m_config.enable_heartbeat; }

  // Update configuration
  void setConfig(const HeartbeatConfig& config);

 private:
  // Send a heartbeat request
  void sendHeartbeat();

  // Create a heartbeat message
  static TinyPbStruct::pb_ptr createHeartbeatRequest();

 private:
  TcpConnection* m_connection {nullptr};
  Reactor* m_reactor {nullptr};
  HeartbeatConfig m_config;
  TimerEvent::ptr m_timer_event {nullptr};
  bool m_started {false};
};

// Server-side heartbeat manager
// Responsible for responding to heartbeat requests
class ServerHeartbeatManager {
 public:
  typedef std::shared_ptr<ServerHeartbeatManager> ptr;

  ServerHeartbeatManager(TcpConnection* conn);
  ~ServerHeartbeatManager();

  // Handle received heartbeat request
  // Returns true if this is a heartbeat message (and handled)
  // Returns false if this is not a heartbeat message
  bool handleHeartbeat(TinyPbStruct* data);

  // Create a heartbeat response
  static TinyPbStruct::pb_ptr createHeartbeatResponse(const std::string& msg_req);

 private:
  TcpConnection* m_connection {nullptr};
};

}

#endif

