# 心跳功能使用示例

## 快速开始

### 1. 在现有客户端代码中启用心跳

假设你已有一个使用 TinyPbRpcChannel 的RPC客户端代码：

**修改前：**
```cpp
#include "tinyrpc/net/tinypb/tinypb_rpc_channel.h"
#include "tinyrpc/net/net_address.h"
#include "your_service.pb.h"

void call_rpc() {
  tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 39999);
  tinyrpc::TinyPbRpcChannel channel(addr);
  YourService_Stub stub(&channel);
  
  // 进行RPC调用...
}
```

**修改后（使用低层TcpClient启用心跳）：**
```cpp
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "tinyrpc/net/net_address.h"
#include "tinyrpc/net/tinypb/tinypb_data.h"
#include "tinyrpc/net/tinypb/tinypb_codec.h"

void call_rpc_with_heartbeat() {
  // 1. 创建TCP客户端
  tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 39999);
  tinyrpc::TcpClient client(addr);
  
  // 2. 配置心跳
  tinyrpc::HeartbeatConfig config;
  config.enable_heartbeat = true;
  config.heartbeat_interval_ms = 30000;  // 30秒
  config.heartbeat_timeout_ms = 90000;   // 90秒
  
  client.setHeartbeatConfig(config);
  client.enableHeartbeat(true);
  
  // 3. 使用客户端...
  // 心跳会在后台自动发送，保持连接活跃
  
  std::cout << "心跳已启用，连接将保持活跃" << std::endl;
}
```

## 完整示例

### 示例1：长连接RPC客户端（带心跳）

```cpp
#include <iostream>
#include <unistd.h>
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "tinyrpc/net/net_address.h"

class LongLivedRpcClient {
public:
  LongLivedRpcClient(const std::string& host, int port) {
    addr_ = std::make_shared<tinyrpc::IPAddress>(host, port);
    client_ = std::make_shared<tinyrpc::TcpClient>(addr_);
    
    // 配置心跳：每30秒发送一次
    tinyrpc::HeartbeatConfig config;
    config.enable_heartbeat = true;
    config.heartbeat_interval_ms = 30000;
    config.heartbeat_timeout_ms = 90000;
    
    client_->setHeartbeatConfig(config);
    client_->enableHeartbeat(true);
    
    std::cout << "RPC客户端已创建，心跳已启用" << std::endl;
  }
  
  ~LongLivedRpcClient() {
    // 心跳会在客户端析构时自动停止
    std::cout << "RPC客户端关闭" << std::endl;
  }
  
  void keepAlive(int seconds) {
    std::cout << "保持连接活跃 " << seconds << " 秒..." << std::endl;
    for (int i = 0; i < seconds; i += 10) {
      sleep(10);
      std::cout << "已运行 " << (i + 10) << " 秒，连接仍然活跃" << std::endl;
    }
  }
  
  // 在这里添加你的RPC调用方法...
  
private:
  tinyrpc::IPAddress::ptr addr_;
  std::shared_ptr<tinyrpc::TcpClient> client_;
};

int main() {
  LongLivedRpcClient client("127.0.0.1", 39999);
  
  // 保持连接活跃120秒
  // 在此期间，心跳会自动发送
  client.keepAlive(120);
  
  return 0;
}
```

### 示例2：可配置心跳的RPC客户端

```cpp
#include <iostream>
#include <memory>
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "tinyrpc/net/net_address.h"

class ConfigurableHeartbeatClient {
public:
  ConfigurableHeartbeatClient(const std::string& host, int port)
    : host_(host), port_(port) {
    addr_ = std::make_shared<tinyrpc::IPAddress>(host, port);
    client_ = std::make_shared<tinyrpc::TcpClient>(addr_);
  }
  
  // 方法1：使用默认心跳配置
  void enableDefaultHeartbeat() {
    client_->enableHeartbeat(true);
    std::cout << "使用默认心跳配置（30秒间隔）" << std::endl;
  }
  
  // 方法2：使用自定义心跳配置
  void enableCustomHeartbeat(int64_t interval_ms, int64_t timeout_ms) {
    tinyrpc::HeartbeatConfig config;
    config.enable_heartbeat = true;
    config.heartbeat_interval_ms = interval_ms;
    config.heartbeat_timeout_ms = timeout_ms;
    
    client_->setHeartbeatConfig(config);
    client_->enableHeartbeat(true);
    
    std::cout << "自定义心跳配置：间隔=" << interval_ms 
              << "ms, 超时=" << timeout_ms << "ms" << std::endl;
  }
  
  // 方法3：禁用心跳
  void disableHeartbeat() {
    client_->enableHeartbeat(false);
    std::cout << "心跳已禁用" << std::endl;
  }
  
  // 方法4：运行时切换心跳配置
  void switchHeartbeatConfig(bool enable, int64_t interval_ms = 30000) {
    if (enable) {
      tinyrpc::HeartbeatConfig config;
      config.enable_heartbeat = true;
      config.heartbeat_interval_ms = interval_ms;
      config.heartbeat_timeout_ms = interval_ms * 3;
      
      client_->setHeartbeatConfig(config);
      client_->enableHeartbeat(true);
      std::cout << "心跳已切换为启用，间隔=" << interval_ms << "ms" << std::endl;
    } else {
      client_->enableHeartbeat(false);
      std::cout << "心跳已切换为禁用" << std::endl;
    }
  }
  
private:
  std::string host_;
  int port_;
  tinyrpc::IPAddress::ptr addr_;
  std::shared_ptr<tinyrpc::TcpClient> client_;
};

int main() {
  ConfigurableHeartbeatClient client("127.0.0.1", 39999);
  
  // 场景1：使用默认配置
  std::cout << "\n=== 场景1：默认心跳配置 ===" << std::endl;
  client.enableDefaultHeartbeat();
  sleep(60);
  
  // 场景2：使用自定义配置（更快的心跳）
  std::cout << "\n=== 场景2：快速心跳（10秒） ===" << std::endl;
  client.enableCustomHeartbeat(10000, 30000);
  sleep(60);
  
  // 场景3：禁用心跳
  std::cout << "\n=== 场景3：禁用心跳 ===" << std::endl;
  client.disableHeartbeat();
  sleep(30);
  
  // 场景4：重新启用心跳
  std::cout << "\n=== 场景4：重新启用心跳 ===" << std::endl;
  client.switchHeartbeatConfig(true, 20000);
  sleep(60);
  
  return 0;
}
```

### 示例3：根据网络质量自适应心跳

```cpp
#include <iostream>
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"

enum NetworkQuality {
  GOOD,      // 网络良好
  FAIR,      // 网络一般
  POOR       // 网络较差
};

class AdaptiveHeartbeatClient {
public:
  AdaptiveHeartbeatClient(const std::string& host, int port) {
    addr_ = std::make_shared<tinyrpc::IPAddress>(host, port);
    client_ = std::make_shared<tinyrpc::TcpClient>(addr_);
  }
  
  void setNetworkQuality(NetworkQuality quality) {
    tinyrpc::HeartbeatConfig config;
    config.enable_heartbeat = true;
    
    switch (quality) {
      case GOOD:
        // 网络好：较长间隔
        config.heartbeat_interval_ms = 60000;  // 60秒
        config.heartbeat_timeout_ms = 180000;  // 180秒
        std::cout << "网络质量：良好 - 心跳间隔60秒" << std::endl;
        break;
        
      case FAIR:
        // 网络一般：中等间隔
        config.heartbeat_interval_ms = 30000;  // 30秒
        config.heartbeat_timeout_ms = 90000;   // 90秒
        std::cout << "网络质量：一般 - 心跳间隔30秒" << std::endl;
        break;
        
      case POOR:
        // 网络差：较短间隔
        config.heartbeat_interval_ms = 15000;  // 15秒
        config.heartbeat_timeout_ms = 60000;   // 60秒
        std::cout << "网络质量：较差 - 心跳间隔15秒" << std::endl;
        break;
    }
    
    client_->setHeartbeatConfig(config);
    client_->enableHeartbeat(true);
  }
  
private:
  tinyrpc::IPAddress::ptr addr_;
  std::shared_ptr<tinyrpc::TcpClient> client_;
};

int main() {
  AdaptiveHeartbeatClient client("127.0.0.1", 39999);
  
  // 根据网络质量调整心跳频率
  std::cout << "模拟不同网络环境下的心跳调整\n" << std::endl;
  
  client.setNetworkQuality(GOOD);
  sleep(120);
  
  client.setNetworkQuality(FAIR);
  sleep(90);
  
  client.setNetworkQuality(POOR);
  sleep(60);
  
  return 0;
}
```

## 编译和运行

### 编译客户端代码

```bash
# 编译你的客户端代码
g++ -g -O0 -std=c++11 -I. -Itinyrpc -Itinyrpc/comm -Itinyrpc/coroutine \
    -Itinyrpc/net -Itinyrpc/net/http -Itinyrpc/net/tcp -Itinyrpc/net/tinypb \
    your_client.cc -o your_client \
    lib/libtinyrpc.a /usr/lib/libprotobuf.a /usr/lib/libtinyxml.a -ldl -pthread
```

### 运行测试

```bash
# 1. 启动服务器
./bin/test_tinypb_server ./conf/test_tinypb_server.xml

# 2. 在另一个终端运行客户端
./your_client

# 3. 观察日志输出
# 你应该能看到定期的心跳日志
```

## 注意事项

1. **心跳间隔选择**：
   - 太短：增加网络负担，消耗资源
   - 太长：可能无法及时检测到连接断开
   - 建议：30-60秒

2. **超时时间设置**：
   - 应该是间隔时间的2-3倍
   - 给网络抖动留有余地

3. **业务逻辑无感知**：
   - 心跳完全透明，不影响正常RPC调用
   - 不需要修改proto文件或业务代码

4. **资源开销**：
   - 每个心跳约60字节
   - 30秒间隔，每小时流量约7KB
   - 对系统性能影响可忽略不计

## 故障排查

### 如何确认心跳正在工作？

**方法1：查看日志**
```bash
# 搜索心跳相关日志
grep -i "heartbeat" server.log
grep -i "heartbeat" client.log
```

**方法2：网络抓包**
```bash
# 使用tcpdump抓包查看心跳消息
sudo tcpdump -i lo -X 'port 39999'
```

**方法3：调试输出**
在代码中添加调试日志：
```cpp
std::cout << "心跳已启用，间隔：" << config.heartbeat_interval_ms << "ms" << std::endl;
```

## 常见问题

**Q1：心跳会影响性能吗？**  
A：几乎没有影响。心跳消息很小（约60字节），即使10秒间隔，每小时也只有约22KB流量。

**Q2：如果服务器不支持心跳怎么办？**  
A：协议是向后兼容的。新客户端发送的心跳会被旧服务器当作普通消息处理（msg_type默认为0）。

**Q3：可以动态调整心跳间隔吗？**  
A：可以。调用 `setHeartbeatConfig()` 和 `enableHeartbeat()` 即可。

**Q4：心跳失败会怎样？**  
A：当前实现中，心跳失败不会主动断开连接。如果需要这个功能，可以在 ClientHeartbeatManager 中添加。

**Q5：服务器端需要配置吗？**  
A：不需要。服务器端会自动处理心跳请求并响应。

## 总结

心跳机制的优势：
- ✅ 保持长连接活跃
- ✅ 及时检测连接状态
- ✅ 防止中间设备断开连接
- ✅ 配置灵活，使用简单
- ✅ 对业务逻辑完全透明
- ✅ 性能开销极小

现在就在你的项目中启用心跳吧！

