# 心跳机制使用说明 (Heartbeat Mechanism)

## 概述

本项目已实现完整的心跳机制，用于保持TCP长连接的活跃状态，防止连接因长时间无数据传输而被中间网络设备断开或超时关闭。

## 功能特性

### 1. 协议扩展
- 在 `TinyPbStruct` 中添加了 `msg_type` 字段，用于区分不同类型的消息
- 支持以下消息类型：
  - `MSG_TYPE_RPC_REQUEST` (0): 普通RPC请求
  - `MSG_TYPE_RPC_RESPONSE` (1): 普通RPC响应
  - `MSG_TYPE_HEARTBEAT_REQUEST` (2): 心跳请求
  - `MSG_TYPE_HEARTBEAT_RESPONSE` (3): 心跳响应

### 2. 编解码器更新
- `TinyPbCodeC` 已更新以支持 `msg_type` 字段
- 协议包大小从 26 字节增加到 30 字节（增加了 4 字节的 `msg_type`）
- 完全向后兼容旧版本（msg_type 默认为 0，即 RPC 请求）

### 3. 心跳管理器

#### ClientHeartbeatManager（客户端心跳管理器）
- 定时发送心跳请求到服务器
- 可配置心跳间隔和超时时间
- 连接建立后自动启动，断开时自动停止

#### ServerHeartbeatManager（服务端心跳管理器）
- 自动检测并响应心跳请求
- 不干扰正常的RPC业务逻辑
- 心跳请求不会被派发到业务处理层

### 4. TcpClient 集成
- 新增 `enableHeartbeat(bool enable)` 方法：启用或禁用心跳
- 新增 `setHeartbeatConfig(const HeartbeatConfig& config)` 方法：配置心跳参数
- 连接成功后自动启动心跳
- 断开连接时自动停止心跳

### 5. TcpConnection 集成
- 服务端自动初始化 `ServerHeartbeatManager`
- 在 `execute()` 中自动处理心跳消息
- 心跳会触发时间轮刷新，保持连接活跃
- 对业务逻辑完全透明

## 使用方法

### 客户端示例

```cpp
#include "tinyrpc/net/tcp/tcp_client.h"
#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "tinyrpc/net/net_address.h"

// 创建客户端
tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>("127.0.0.1", 39999);
tinyrpc::TcpClient client(addr);

// 配置心跳参数
tinyrpc::HeartbeatConfig config;
config.enable_heartbeat = true;
config.heartbeat_interval_ms = 30000;  // 30秒发送一次心跳
config.heartbeat_timeout_ms = 90000;   // 90秒无心跳则超时

// 应用配置并启用心跳
client.setHeartbeatConfig(config);
client.enableHeartbeat(true);

// 正常使用客户端进行RPC调用
// 心跳会在后台自动发送
```

### 服务端配置

服务端无需额外配置，`TcpConnection` 会自动处理心跳消息：

1. 接收到心跳请求时，自动发送心跳响应
2. 心跳消息会刷新连接的时间轮，防止超时断开
3. 心跳处理对业务逻辑完全透明

## 配置参数说明

### HeartbeatConfig 结构体

```cpp
struct HeartbeatConfig {
  int64_t heartbeat_interval_ms {30000};   // 心跳发送间隔（毫秒）
  int64_t heartbeat_timeout_ms {90000};    // 心跳超时时间（毫秒）
  bool enable_heartbeat {true};            // 是否启用心跳
};
```

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `heartbeat_interval_ms` | int64_t | 30000 | 心跳发送间隔（毫秒） |
| `heartbeat_timeout_ms` | int64_t | 90000 | 心跳超时时间（毫秒），超过此时间未收到心跳则认为连接失效 |
| `enable_heartbeat` | bool | true | 是否启用心跳功能 |

### 配置建议

1. **短连接场景**：可以不启用心跳
   - RPC 调用完成后立即断开连接
   - 不需要保持长连接活跃

2. **长连接场景**：建议启用心跳
   - 连接保持较长时间
   - 间隔时间建议：30-60秒
   - 超时时间建议：间隔时间的 2-3 倍

3. **网络质量较差环境**：
   - 适当缩短心跳间隔（如 15-20 秒）
   - 增加超时时间容差（如间隔的 4-5 倍）

## 测试方法

### 1. 编译项目

```bash
cd /home/ldh/project/MyRPC
make clean
make
```

### 2. 启动服务器

```bash
./bin/test_tinypb_server ./conf/test_tinypb_server.xml
```

### 3. 查看心跳演示

```bash
./bin/test_heartbeat_demo
```

### 4. 在客户端代码中启用心跳

修改现有的客户端测试代码，添加心跳配置（如上面的示例）

### 5. 观察日志

**服务器端日志关键字：**
- `Received heartbeat request` - 收到心跳请求
- `Heartbeat response sent` - 发送心跳响应

**客户端日志关键字：**
- `Heartbeat request sent` - 发送心跳请求
- `Received heartbeat response` - 收到心跳响应
- `Heartbeat started` - 心跳已启动
- `ClientHeartbeatManager started` - 心跳管理器启动

## 实现细节

### 文件结构

**新增文件：**
- `tinyrpc/net/tcp/heartbeat_manager.h` - 心跳管理器头文件
- `tinyrpc/net/tcp/heartbeat_manager.cc` - 心跳管理器实现

**修改文件：**
- `tinyrpc/net/tinypb/tinypb_data.h` - 添加消息类型枚举和字段
- `tinyrpc/net/tinypb/tinypb_codec.cc` - 更新编解码逻辑支持 msg_type
- `tinyrpc/net/tcp/tcp_connection.h/.cc` - 集成服务端心跳处理
- `tinyrpc/net/tcp/tcp_client.h/.cc` - 集成客户端心跳发送
- `tinyrpc/net/tcp/CMakeLists.txt` - 添加新头文件

### 协议格式

心跳消息使用标准的 TinyPb 协议格式：

```
[PB_START][pk_len][msg_req_len][msg_req][service_name_len][service_name]
[msg_type][err_code][err_info_len][err_info][pb_data][checksum][PB_END]
```

心跳消息的特点：
- `service_name` = "HEARTBEAT"
- `msg_type` = 2 (请求) 或 3 (响应)
- `pb_data` = 空
- `err_code` = 0
- `err_info` = 空

### 工作流程

#### 客户端：
1. 连接建立后，启动心跳定时器
2. 定时器触发时，构造心跳请求消息
3. 通过 TcpConnection 的 OutBuffer 发送心跳请求
4. 接收到心跳响应时记录日志（可选）

#### 服务端：
1. TcpConnection 在 execute() 中解析接收到的消息
2. 检测到 msg_type 为 HEARTBEAT_REQUEST 时
3. 构造心跳响应消息并发送
4. 刷新连接的时间轮槽位
5. 返回 true 表示已处理，不再派发给业务层

## 注意事项

1. **协议兼容性**：
   - 新版本客户端可以与旧版本服务器通信（msg_type 默认为 0）
   - 旧版本客户端与新版本服务器通信时，msg_type 会被解析为 0（RPC 请求）

2. **性能影响**：
   - 心跳消息非常小（约 60 字节），对网络带宽影响极小
   - 30秒间隔的心跳，每小时仅发送 120 次，流量约 7KB

3. **与时间轮的配合**：
   - 心跳会触发时间轮刷新，延长连接的存活时间
   - 建议心跳间隔小于时间轮超时时间的 1/2

4. **线程安全**：
   - 心跳定时器在 Reactor 的事件循环中执行
   - 发送操作通过 TcpBuffer 进行，已有互斥保护

## 故障排查

### 心跳未发送

1. 检查是否调用了 `enableHeartbeat(true)`
2. 检查 `HeartbeatConfig.enable_heartbeat` 是否为 true
3. 检查连接是否成功建立
4. 查看日志中是否有 "Heartbeat started" 消息

### 心跳发送但无响应

1. 检查服务器是否正常运行
2. 检查网络连接是否正常
3. 查看服务器日志，确认收到心跳请求
4. 检查防火墙设置

### 连接仍然超时断开

1. 检查心跳间隔是否小于超时时间
2. 检查时间轮配置（服务器端）
3. 增加心跳频率或调整时间轮参数

## 示例应用场景

1. **长连接RPC服务**：客户端与服务器保持长时间连接，定期发送业务请求
2. **消息推送服务**：客户端保持连接以接收服务器推送的消息
3. **分布式系统**：微服务之间的长连接通信
4. **IoT设备**：设备与服务器之间的长连接保持

## 总结

本心跳机制的主要优势：

✅ **完整的协议支持** - 扩展了 TinyPb 协议以支持心跳消息  
✅ **自动化** - 客户端自动发送，服务端自动响应，无需业务代码干预  
✅ **可配置** - 灵活的参数配置，适应不同场景  
✅ **兼容性好** - 与现有RPC业务逻辑完全兼容，向后兼容旧版本  
✅ **轻量级** - 心跳消息小，对性能和带宽影响极小  
✅ **易于使用** - 简单的 API，几行代码即可启用  

---

*最后更新：2025-10-29*

