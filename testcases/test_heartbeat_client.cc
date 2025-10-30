#include <iostream>
#include <unistd.h>
#include <google/protobuf/service.h>
#include "tinyrpc/net/tinypb/tinypb_rpc_channel.h"
#include "tinyrpc/net/tinypb/tinypb_rpc_controller.h"
#include "tinyrpc/net/net_address.h"
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "test_tinypb_server.pb.h"

// Custom RPC channel that exposes the underlying TcpClient
class HeartbeatRpcChannel : public tinyrpc::TinyPbRpcChannel {
public:
  HeartbeatRpcChannel(tinyrpc::NetAddress::ptr addr) 
    : tinyrpc::TinyPbRpcChannel(addr) {
  }

  // Enable heartbeat on the internal client
  void enableHeartbeat(bool enable, int64_t interval_ms = 10000, int64_t timeout_ms = 30000) {
    if (m_client) {
      tinyrpc::HeartbeatConfig config;
      config.enable_heartbeat = enable;
      config.heartbeat_interval_ms = interval_ms;
      config.heartbeat_timeout_ms = timeout_ms;
      
      m_client->setHeartbeatConfig(config);
      m_client->enableHeartbeat(enable);
      
      std::cout << "Heartbeat " << (enable ? "enabled" : "disabled") 
                << " with interval=" << interval_ms << "ms" << std::endl;
    }
  }
};

void test_heartbeat_rpc_calls() {
  std::cout << "====================================" << std::endl;
  std::cout << "Test RPC with Heartbeat - Start" << std::endl;
  std::cout << "====================================" << std::endl;

  tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 39999);
  HeartbeatRpcChannel channel(addr);
  
  // Enable heartbeat with 10 second interval
  channel.enableHeartbeat(true, 10000, 30000);
  
  QueryService_Stub stub(&channel);

  // Make several RPC calls with delays
  for (int i = 0; i < 3; i++) {
    tinyrpc::TinyPbRpcController controller;
    controller.SetTimeout(5000);

    queryAgeReq req;
    queryAgeRes res;
    req.set_id(i + 1);

    std::cout << "====================================" << std::endl;
    std::cout << "RPC Call " << (i + 1) << ": query_age" << std::endl;
    std::cout << "Request: " << req.ShortDebugString() << std::endl;

    stub.query_age(&controller, &req, &res, NULL);

    if (controller.ErrorCode() != 0) {
      std::cout << "RPC failed: error_code=" << controller.ErrorCode() 
                << ", error_info=" << controller.ErrorText() << std::endl;
    } else {
      std::cout << "RPC success: " << res.ShortDebugString() << std::endl;
    }

    // Sleep between calls to observe heartbeat
    if (i < 2) {
      std::cout << "Sleeping for 15 seconds (heartbeat should be sent)..." << std::endl;
      sleep(15);
    }
  }

  std::cout << "====================================" << std::endl;
  std::cout << "Keeping connection alive for 30 more seconds..." << std::endl;
  std::cout << "You should see heartbeat packets being sent" << std::endl;
  std::cout << "====================================" << std::endl;
  
  sleep(30);

  std::cout << "Test finished" << std::endl;
}

int main(int argc, char* argv[]) {
  test_heartbeat_rpc_calls();
  return 0;
}

