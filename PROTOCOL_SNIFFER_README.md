# TinyRPC 协议嗅探功能使用指南

## 概述

协议嗅探功能允许一个TinyRPC服务器同时支持HTTP和TinyPB两种协议，无需启动多个服务器。服务器会自动检测客户端发送的协议类型并使用相应的编解码器和分发器进行处理。

## 工作原理

### 协议检测机制

`ProtocolSniffer` 通过检查接收到的数据的首字节来判断协议类型：

1. **TinyPB 协议**: 以 `0x02` 开头
2. **HTTP 协议**: 以HTTP方法开头 (GET, POST, PUT, DELETE等)

### 架构组件

- **ProtocolSniffer**: 协议嗅探器，负责检测协议类型并委托给对应的codec
- **MultiDispatcher**: 多协议分发器，根据数据类型分发到HTTP或TinyPB处理器
- **HttpCodeC / TinyPbCodeC**: 各自的编解码器
- **HttpDispatcher / TinyPbRpcDispatcher**: 各自的业务分发器

## 快速开始

### 1. 配置文件设置

在配置文件中将协议类型设置为 `Sniff`:

```xml
<?xml version="1.0" encoding="UTF-8" ?>
<root>
  <log>
    <log_path>./</log_path>
    <log_prefix>test_sniff_server</log_prefix>
    <log_max_file_size>5</log_max_file_size>
    <rpc_log_level>INFO</rpc_log_level>
    <app_log_level>INFO</app_log_level>
    <log_sync_inteval>500</log_sync_inteval>
  </log>

  <coroutine>
    <coroutine_stack_size>256</coroutine_stack_size>
    <coroutine_pool_size>1000</coroutine_pool_size>
  </coroutine>

  <msg_req_len>20</msg_req_len>
  <max_connect_timeout>75</max_connect_timeout>
  <iothread_num>4</iothread_num>

  <time_wheel>
    <bucket_num>6</bucket_num>
    <inteval>10</inteval>
  </time_wheel>

  <server>
    <ip>0.0.0.0</ip>
    <port>20000</port>
    <!-- 关键: 使用 Sniff 协议 -->
    <protocal>Sniff</protocal>
  </server>
</root>
```

### 2. 服务器端代码

```cpp
#include "tinyrpc/comm/start.h"
#include "tinyrpc/net/http/http_servlet.h"
#include "your_service.pb.h"

// 定义HTTP Servlet
class MyHttpServlet : public tinyrpc::HttpServlet {
 public:
  void handle(tinyrpc::HttpRequest* req, tinyrpc::HttpResponse* res) {
    setHttpCode(res, tinyrpc::HTTP_OK);
    setHttpContentType(res, "text/html;charset=utf-8");
    setHttpBody(res, "<html><body>Hello from HTTP!</body></html>");
  }

  std::string getServletName() {
    return "MyHttpServlet";
  }
};

// 定义TinyPB Service
class MyServiceImpl : public MyService {
 public:
  void my_method(google::protobuf::RpcController* controller,
                 const MyRequest* request,
                 MyResponse* response,
                 google::protobuf::Closure* done) {
    response->set_message("Hello from TinyPB!");
    if (done) done->Run();
  }
};

int main(int argc, char* argv[]) {
  // 初始化配置
  tinyrpc::InitConfig(argv[1]);

  // 注册HTTP Servlet
  REGISTER_HTTP_SERVLET("/hello", MyHttpServlet);

  // 注册TinyPB Service
  REGISTER_SERVICE(MyServiceImpl);

  // 启动服务器 (同时支持HTTP和TinyPB)
  tinyrpc::StartRpcServer();
  
  return 0;
}
```

### 3. 编译和运行

```bash
# 编译
make -j4

# 编译协议嗅探测试服务器
make bin/test_sniff_server

# 运行
./bin/test_sniff_server ./conf/test_sniff_server.xml
```

### 4. 测试

#### 测试 HTTP 协议

```bash
# 使用 curl 测试 HTTP 端点
curl 'http://localhost:20000/qps?id=123'
curl 'http://localhost:20000/info'

# 预期输出:
# <html><body><h1>Welcome to TinyRPC Protocol Sniffer!</h1>...
```

#### 测试 TinyPB 协议

```bash
# 使用 TinyPB 客户端测试
./bin/test_tinypb_server_client

# 或者在代码中使用:
tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 20000);
tinyrpc::TinyPbRpcChannel channel(addr);
QueryService_Stub stub(&channel);

queryAgeReq req;
req.set_id(123);
queryAgeRes res;

tinyrpc::TinyPbRpcController controller;
controller.SetTimeout(5000);
stub.query_age(&controller, &req, &res, NULL);
```

## 完整示例

项目中包含了完整的示例程序：

- **服务器**: `testcases/test_sniff_server.cc`
- **配置文件**: `conf/test_sniff_server.xml`

该示例展示了如何在一个服务器中同时提供：
- HTTP 端点: `/qps`, `/info`
- TinyPB 服务: `QueryService` (query_name, query_age)

## 协议检测日志

当服务器检测到协议时，会在日志中输出：

```
[INFO] Protocol sniffing: HTTP protocol detected and codec set
# 或
[INFO] Protocol sniffing: TinyPB protocol detected and codec set
```

## 性能考虑

1. **首次连接**: 协议检测会在首次接收数据时进行，对性能影响极小
2. **后续请求**: 一旦协议确定，后续请求不再需要检测
3. **内存开销**: 每个连接会同时持有HTTP和TinyPB的codec实例

## 限制和注意事项

1. **协议不可混用**: 同一个TCP连接只能使用一种协议，不能在同一连接中混用HTTP和TinyPB
2. **首包检测**: 需要接收到足够的数据才能判断协议类型（至少4字节）
3. **默认行为**: 如果无法明确判断协议，默认当作HTTP处理

## 实现细节

### 关键文件

- `tinyrpc/net/protocol_sniffer.h/cc`: 协议嗅探器实现
- `tinyrpc/net/multi_dispatcher.h/cc`: 多协议分发器实现
- `tinyrpc/net/tcp/tcp_connection.cc`: 集成协议嗅探的连接处理
- `tinyrpc/comm/config.cc`: 配置文件解析支持Sniff协议

### 协议检测逻辑

```cpp
ProtocalType ProtocolSniffer::detectProtocol(TcpBuffer* buf) {
  char first_byte = buffer[0];
  
  // TinyPB 以 0x02 开头
  if (first_byte == 0x02) {
    return TinyPb_Protocal;
  }
  
  // HTTP 以方法名开头 (GET, POST等)
  if (starts_with_http_method(buffer)) {
    return Http_Protocal;
  }
  
  // 需要更多数据
  return Sniff_Protocal;
}
```

## 常见问题

### Q: 为什么需要协议嗅探？
A: 避免运行多个服务器，简化部署和运维，节省资源。

### Q: 会影响性能吗？
A: 影响极小。协议检测只在连接建立时进行一次，后续请求直接使用已确定的协议。

### Q: 可以支持更多协议吗？
A: 可以！只需要在`ProtocolSniffer::detectProtocol()`中添加新的检测逻辑，并在`MultiDispatcher`中注册对应的dispatcher。

### Q: 如果两个协议的首字节相同怎么办？
A: 需要使用更复杂的检测逻辑，比如检查更多字节或使用状态机。当前实现假设HTTP和TinyPB的首字节不同。

## 调试技巧

1. **启用DEBUG日志**: 在配置文件中设置 `<rpc_log_level>DEBUG</rpc_log_level>`
2. **查看协议检测日志**: 搜索 "Detected" 关键字
3. **使用tcpdump抓包**: `tcpdump -i lo -X -s 0 port 20000`

## 贡献

欢迎提交Issue和Pull Request来改进协议嗅探功能！

## 许可证

与TinyRPC主项目相同

