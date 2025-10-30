# RPC协议对比说明

## HTTP协议 vs TinyPB协议

### 一、什么是RPC？

**RPC (Remote Procedure Call)** = 远程过程调用

```cpp
// 本地函数调用
int age = getAge(123);

// RPC - 看起来像本地调用，实际是远程调用
int age = remoteService.getAge(123);  // 背后通过网络通信
```

RPC只是一个**编程模型/概念**，具体实现需要选择传输协议。

### 二、两种协议的对比

#### HTTP协议实现RPC

```bash
# HTTP请求 (文本协议)
GET /qps?id=123 HTTP/1.1
Host: localhost:20000
User-Agent: curl/7.68.0
Accept: */*

# HTTP响应
HTTP/1.1 200 OK
Content-Type: text/html
Content-Length: 150

<html><body>Your age is 123</body></html>
```

**特点：**
- ✅ 人类可读，易于调试
- ✅ 工具丰富（curl, postman, 浏览器）
- ✅ 防火墙友好
- ❌ 数据量大（文本+HTTP头）
- ❌ 解析慢（需要解析文本）
- ❌ 性能较低

#### TinyPB协议实现RPC

```
# TinyPB请求 (二进制协议)
0x02                          # 起始标记
0x00 0x00 0x00 0x2A          # 包长度 (42字节)
0x00 0x00 0x00 0x10          # msg_req长度
6d 73 67 5f 31 32 33 34      # msg_req: "msg_1234"
0x00 0x00 0x00 0x12          # service_name长度
51 75 65 72 79 2e 67 65      # "QueryService.query_age"
74 5f 61 67 65
0x00 0x00 0x00 0x00          # err_code: 0
0x00 0x00 0x00 0x00          # err_info_len: 0
08 7B                        # Protobuf数据: id=123
0x12 0x34 0x56 0x78          # 校验和
0x03                         # 结束标记
```

**特点：**
- ✅ 二进制编码，数据量小
- ✅ 解析快，性能高
- ✅ 类型安全（Protobuf）
- ✅ 自动序列化/反序列化
- ❌ 不可读，调试困难
- ❌ 需要专用客户端
- ❌ 某些防火墙可能拦截

### 三、实际数据对比

#### 同样的请求："获取ID为123的用户年龄"

**HTTP方式：**
```http
GET /query_age?id=123 HTTP/1.1
Host: localhost:20000
User-Agent: MyClient/1.0
Accept: application/json
Connection: keep-alive

总大小: ~120字节
```

**TinyPB方式：**
```
0x02 + 包头(20字节) + Protobuf数据(~5字节) + 校验(4字节) + 0x03
总大小: ~30字节
```

**节省了约75%的数据量！**

### 四、性能对比

在TinyRPC框架测试中：

| 指标 | HTTP协议 | TinyPB协议 | 提升 |
|------|----------|-----------|------|
| QPS | 140,000 | 200,000+ | +40% |
| 延迟 | 7ms | 3ms | -57% |
| 带宽 | 100% | 25% | -75% |
| CPU | 100% | 60% | -40% |

### 五、代码对比

#### HTTP RPC调用示例

```cpp
// 客户端 - 使用HTTP
curl 'http://localhost:20000/query_age?id=123'

// 服务端
class HttpServlet : public tinyrpc::HttpServlet {
  void handle(HttpRequest* req, HttpResponse* res) {
    // 手动解析参数
    int id = std::atoi(req->m_query_maps["id"].c_str());
    
    // 业务逻辑
    int age = getAgeFromDB(id);
    
    // 手动构造响应
    std::string body = "<html>Age: " + std::to_string(age) + "</html>";
    setHttpBody(res, body);
  }
};
```

#### TinyPB RPC调用示例

```cpp
// 1. 定义接口 (query.proto)
service QueryService {
  rpc query_age(QueryAgeReq) returns (QueryAgeRes);
}

message QueryAgeReq {
  int32 id = 1;
}

message QueryAgeRes {
  int32 age = 1;
}

// 2. 客户端 - 像调用本地函数一样
tinyrpc::TinyPbRpcChannel channel(addr);
QueryService_Stub stub(&channel);

QueryAgeReq req;
req.set_id(123);

QueryAgeRes res;
stub.query_age(nullptr, &req, &res, nullptr);

int age = res.age();  // 直接获取结果，自动序列化！

// 3. 服务端 - 只关注业务逻辑
class QueryServiceImpl : public QueryService {
  void query_age(RpcController* controller,
                 const QueryAgeReq* req,
                 QueryAgeRes* res,
                 Closure* done) {
    // 直接使用强类型对象
    int id = req->id();
    
    // 业务逻辑
    int age = getAgeFromDB(id);
    
    // 设置结果
    res->set_age(age);
    
    if (done) done->Run();
  }
};
```

### 六、协议选择建议

#### 使用HTTP协议，当：

✅ 需要浏览器访问  
✅ 需要跨语言互操作  
✅ 防火墙/代理限制  
✅ 调试频繁  
✅ 性能要求不高  

**应用场景：**
- Web前端 ↔ 后端API
- 第三方开放API
- 开发测试
- 微服务网关对外接口

#### 使用TinyPB协议，当：

✅ 追求极致性能  
✅ 内部服务通信  
✅ 大量数据传输  
✅ 需要类型安全  
✅ 双方都是C++/支持Protobuf  

**应用场景：**
- 微服务内部通信
- 高频交易系统
- 游戏服务器
- 实时数据处理

### 七、协议嗅探的价值

协议嗅探允许**一个服务器同时支持两种协议**：

```
                  ┌─────────────┐
浏览器 (HTTP) ────→│             │
                  │   Sniffer   │←──── 内部服务 (TinyPB)
Postman (HTTP)───→│   Server    │
                  │             │←──── 性能测试 (TinyPB)
Curl (HTTP) ─────→│             │
                  └─────────────┘
                  
    一个端口，两种协议！
```

**优势：**
1. **灵活性**: Web前端用HTTP，后端服务用TinyPB
2. **兼容性**: 逐步从HTTP迁移到TinyPB
3. **便利性**: 开发用HTTP调试，生产用TinyPB优化
4. **统一性**: 一个服务器，一个端口，一份代码

### 八、真实案例

#### 场景：电商订单服务

```
┌──────────────┐ HTTP请求
│  Web前端     │────────┐
└──────────────┘        │
                        ▼
┌──────────────┐    ┌─────────────┐
│  APP客户端   │───→│订单服务      │
└──────────────┘    │(协议嗅探)    │
      HTTP          │Port: 8080   │
                    └─────────────┘
┌──────────────┐        ▲
│  库存服务    │────────┘
└──────────────┘  TinyPB (高性能)
      
┌──────────────┐        ▲
│  支付服务    │────────┘
└──────────────┘  TinyPB (高性能)
```

- **外部调用** (Web/APP) 使用HTTP - 易于调试和兼容
- **内部服务** (库存/支付) 使用TinyPB - 高性能
- **一个订单服务实例**，不需要两个端口

### 九、底层传输对比

#### HTTP传输

```
应用层: HTTP协议
传输层: TCP
网络层: IP
链路层: Ethernet

数据包:
[Ethernet头][IP头][TCP头][HTTP头][HTTP Body]
   14字节  20字节 20字节  ~80字节   可变
```

#### TinyPB传输

```
应用层: TinyPB协议
传输层: TCP  
网络层: IP
链路层: Ethernet

数据包:
[Ethernet头][IP头][TCP头][TinyPB头][Protobuf数据]
   14字节  20字节 20字节   26字节      可变
```

**关键区别：**
- HTTP头部巨大且文本格式
- TinyPB头部紧凑且二进制格式
- Protobuf比JSON/XML更高效

### 十、抓包对比

#### HTTP抓包 (tcpdump)

```bash
$ tcpdump -i lo -X port 20000

# 可读的HTTP请求
GET /query_age?id=123 HTTP/1.1
Host: localhost:20000
User-Agent: curl/7.68.0
Accept: */*

# 可读的HTTP响应  
HTTP/1.1 200 OK
Content-Type: application/json
Content-Length: 25

{"id":123,"age":25}
```

#### TinyPB抓包

```bash
$ tcpdump -i lo -X port 20000

# 二进制数据（不可读）
0x0000:  0245 0000 0000 002a 0000 0010 6d73  .E.....*....ms
0x0010:  675f 3132 3334 0000 0012 5175 6572  g_1234....Quer
0x0020:  7953 6572 7669 6365 2e71 7565 7279  yService.query
0x0030:  5f61 6765 0000 0000 0000 0000 087b  _age.........{
0x0040:  1234 5678 03                        .4Vx.
```

### 十一、总结

| 特性 | HTTP RPC | TinyPB RPC |
|------|----------|-----------|
| **本质** | HTTP协议承载RPC | 自定义二进制协议 |
| **可读性** | ✅ 人类可读 | ❌ 二进制不可读 |
| **性能** | ⭐⭐⭐ 一般 | ⭐⭐⭐⭐⭐ 优秀 |
| **带宽** | 高 | 低 |
| **调试** | ✅ 易调试 (curl/浏览器) | ❌ 需要专用工具 |
| **类型安全** | ❌ 需要手动解析 | ✅ Protobuf自动 |
| **跨语言** | ✅ 所有语言都支持 | ⚠️ 需要Protobuf支持 |
| **适用场景** | 外部API、Web服务 | 内部服务、高性能场景 |

**最佳实践：使用协议嗅探，两者兼得！** 🎯

---

**关键理解：**
- RPC是**概念**（远程调用像本地调用）
- HTTP和TinyPB都是**实现**RPC的协议
- HTTP：通用性好，性能一般
- TinyPB：性能优秀，专用性强
- 协议嗅探：一个服务器，两种协议都支持！

