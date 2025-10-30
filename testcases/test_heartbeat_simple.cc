#include <iostream>
#include <unistd.h>
#include <google/protobuf/service.h>
#include "tinyrpc/net/tinypb/tinypb_rpc_channel.h"
#include "tinyrpc/net/tinypb/tinypb_rpc_controller.h"
#include "tinyrpc/net/net_address.h"
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "test_tinypb_server.pb.h"

// Extended RPC channel with heartbeat support
class HeartbeatChannel : public tinyrpc::TinyPbRpcChannel {
public:
  HeartbeatChannel(tinyrpc::NetAddress::ptr addr) 
    : tinyrpc::TinyPbRpcChannel(addr) {
  }

  void configureHeartbeat(int64_t interval_ms, int64_t timeout_ms) {
    if (m_client) {
      tinyrpc::HeartbeatConfig config;
      config.enable_heartbeat = true;
      config.heartbeat_interval_ms = interval_ms;
      config.heartbeat_timeout_ms = timeout_ms;
      
      m_client->setHeartbeatConfig(config);
      m_client->enableHeartbeat(true);
      
      std::cout << "Heartbeat configured: interval=" << interval_ms 
                << "ms, timeout=" << timeout_ms << "ms" << std::endl;
    }
  }
};

int main(int argc, char* argv[]) {
  std::cout << "====================================" << std::endl;
  std::cout << "Simple Heartbeat Test" << std::endl;
  std::cout << "====================================" << std::endl;

  tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 39999);
  HeartbeatChannel channel(addr);
  
  // Configure heartbeat: 5 second interval
  channel.configureHeartbeat(5000, 15000);
  
  QueryService_Stub stub(&channel);

  // Make one RPC call to establish connection
  tinyrpc::TinyPbRpcController controller;
  controller.SetTimeout(5000);

  queryAgeReq req;
  queryAgeRes res;
  req.set_id(123);

  std::cout << "Making initial RPC call..." << std::endl;
  std::cout << "Request: " << req.ShortDebugString() << std::endl;

  stub.query_age(&controller, &req, &res, NULL);

  if (controller.ErrorCode() != 0) {
    std::cout << "RPC failed: " << controller.ErrorText() << std::endl;
  } else {
    std::cout << "RPC success: " << res.ShortDebugString() << std::endl;
  }

  std::cout << "====================================" << std::endl;
  std::cout << "Connection established" << std::endl;
  std::cout << "Keeping alive for 60 seconds..." << std::endl;
  std::cout << "Watch server logs for heartbeat packets" << std::endl;
  std::cout << "====================================" << std::endl;

  // Keep connection alive
  for (int i = 0; i < 12; i++) {
    sleep(5);
    std::cout << "Still alive... (" << (i+1)*5 << " seconds)" << std::endl;
  }

  std::cout << "====================================" << std::endl;
  std::cout << "Test Complete" << std::endl;
  std::cout << "====================================" << std::endl;

  return 0;
}

