# 协议嗅探快速开始指南

## 一分钟快速体验

### 1. 编译项目

```bash
cd /home/ldh/project/MyRPC

# 编译TinyRPC库和测试程序
make -j4
make bin/test_sniff_server
```

### 2. 启动协议嗅探服务器

```bash
# 方式1: 使用启动脚本 (推荐)
./run_sniff_server.sh

# 方式2: 直接运行
./bin/test_sniff_server ./conf/test_sniff_server.xml
```

### 3. 测试服务器

```bash
# 运行自动测试脚本
./test_sniff_protocol.sh

# 或手动测试HTTP协议
curl 'http://localhost:20000/qps?id=123'
curl 'http://localhost:20000/info'

# 手动测试TinyPB协议
./bin/test_tinypb_server_client
```

## 项目修改说明

为了实现协议嗅探功能，项目进行了以下修改：

### 新增文件

1. **协议嗅探核心**
   - `tinyrpc/net/protocol_sniffer.h/cc` - 协议检测器
   - `tinyrpc/net/multi_dispatcher.h/cc` - 多协议分发器

2. **测试和配置**
   - `testcases/test_sniff_server.cc` - 协议嗅探测试服务器
   - `conf/test_sniff_server.xml` - 服务器配置文件

3. **脚本和文档**
   - `run_sniff_server.sh` - 启动脚本
   - `test_sniff_protocol.sh` - 测试脚本
   - `PROTOCOL_SNIFFER_README.md` - 详细文档
   - `QUICKSTART_SNIFF.md` - 本文件

### 修改文件

1. **tinyrpc/net/tcp/tcp_connection.cc**
   - 修改 `execute()` 方法支持协议嗅探
   - 添加协议检测逻辑

2. **tinyrpc/comm/config.cc**
   - 添加对 `Sniff` 协议类型的支持
   - 配置文件解析支持新协议

3. **tinyrpc/net/tcp/tcp_server.cc** (已有支持)
   - `registerService()` 方法已支持 Sniff_Protocal
   - `registerHttpServlet()` 方法已支持 Sniff_Protocal

4. **makefile**
   - 添加 `test_sniff_server` 编译规则

## 工作流程

```
客户端连接
    ↓
接收数据到Buffer
    ↓
ProtocolSniffer检测协议
    ├─→ 检测到HTTP (首字节为GET/POST等)
    │       ↓
    │   使用HttpCodeC解码
    │       ↓
    │   创建HttpRequest对象
    │       ↓
    │   HttpDispatcher分发
    │       ↓
    │   执行HttpServlet
    │
    └─→ 检测到TinyPB (首字节为0x02)
            ↓
        使用TinyPbCodeC解码
            ↓
        创建TinyPbStruct对象
            ↓
        TinyPbRpcDispatcher分发
            ↓
        执行Protobuf Service
```

## 核心代码示例

### 配置文件 (Sniff协议)

```xml
<server>
  <ip>0.0.0.0</ip>
  <port>20000</port>
  <protocal>Sniff</protocal>  <!-- 启用协议嗅探 -->
</server>
```

### 服务器代码

```cpp
// 初始化配置
tinyrpc::InitConfig("conf/test_sniff_server.xml");

// 注册HTTP端点
REGISTER_HTTP_SERVLET("/qps", QPSHttpServlet);
REGISTER_HTTP_SERVLET("/info", InfoHttpServlet);

// 注册TinyPB服务
REGISTER_SERVICE(QueryServiceImpl);

// 启动服务器 (自动支持两种协议)
tinyrpc::StartRpcServer();
```

## 协议检测逻辑

```cpp
// protocol_sniffer.cc
ProtocalType ProtocolSniffer::detectProtocol(TcpBuffer* buf) {
  char first_byte = buffer[0];
  
  // TinyPB协议: 以0x02开头
  if (first_byte == 0x02) {
    return TinyPb_Protocal;
  }
  
  // HTTP协议: 以HTTP方法开头
  if (buffer starts with "GET " || "POST" || ...) {
    return Http_Protocal;
  }
  
  // 需要更多数据
  return Sniff_Protocal;
}
```

## 常用命令

### 启动和停止

```bash
# 启动
./run_sniff_server.sh

# 查看进程
ps aux | grep test_sniff_server

# 停止
pkill -f test_sniff_server
# 或
kill <PID>
```

### 查看日志

```bash
# 应用日志
tail -f bin/test_sniff_server_*_app_*.log

# RPC日志
tail -f bin/test_sniff_server_*_rpc_*.log

# 输出日志
tail -f bin/sniff_server_output.log
```

### 测试

```bash
# HTTP测试
curl 'http://localhost:20000/qps?id=123'
curl 'http://localhost:20000/info'

# 完整测试
./test_sniff_protocol.sh

# 网络抓包
tcpdump -i lo -X -s 0 port 20000
```

## 性能测试

```bash
# HTTP QPS测试 (需要安装wrk)
wrk -c 1000 -t 8 -d 30 --latency 'http://localhost:20000/qps?id=1'

# 预期结果: 与纯HTTP服务器相当 (协议检测开销极小)
```

## 故障排查

### 问题1: 编译失败

```bash
# 检查依赖
which protoc
ls /usr/lib/libprotobuf.a
ls /usr/lib/libtinyxml.a

# 重新编译
make clean
make -j4
```

### 问题2: 服务器启动失败

```bash
# 检查端口占用
netstat -tuln | grep 20000

# 查看日志
tail -f bin/sniff_server_output.log
```

### 问题3: 协议检测失败

```bash
# 启用DEBUG日志
# 修改 conf/test_sniff_server.xml:
<rpc_log_level>DEBUG</rpc_log_level>
<app_log_level>DEBUG</app_log_level>

# 重启服务器并查看详细日志
```

## 与原有功能对比

| 功能 | 纯HTTP服务器 | 纯TinyPB服务器 | 协议嗅探服务器 |
|------|------------|--------------|--------------|
| 支持HTTP | ✓ | ✗ | ✓ |
| 支持TinyPB | ✗ | ✓ | ✓ |
| 需要启动多个服务器 | 需要 | 需要 | 不需要 |
| 配置复杂度 | 简单 | 简单 | 简单 |
| 性能开销 | 无 | 无 | 极小 |
| 内存开销 | 低 | 低 | 略高 |

## 下一步

- 查看 `PROTOCOL_SNIFFER_README.md` 了解更多技术细节
- 修改 `test_sniff_server.cc` 添加你自己的服务
- 集成到你的项目中

## 支持

如有问题，请查看：
1. `PROTOCOL_SNIFFER_README.md` - 完整文档
2. 项目日志文件
3. 提交 GitHub Issue

