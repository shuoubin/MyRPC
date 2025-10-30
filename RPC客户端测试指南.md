# TinyRPC 客户端测试指南

## 📚 概述

`test_sniff_rpc_client` 是一个功能完整的RPC客户端测试工具，用于测试协议嗅探服务器的TinyPB RPC功能。

## 🚀 快速开始

### 1. 启动服务器

```bash
# 启动协议嗅探服务器
./run_sniff_server.sh
```

### 2. 运行客户端测试

```bash
# 运行所有测试
./bin/test_sniff_rpc_client

# 或者指定测试类型
./bin/test_sniff_rpc_client -t age      # 只测试query_age
./bin/test_sniff_rpc_client -t name     # 只测试query_name
./bin/test_sniff_rpc_client -t batch    # 批量测试
./bin/test_sniff_rpc_client -t perf     # 性能测试
```

## 📖 命令行参数

```
Usage: ./bin/test_sniff_rpc_client [options]

Options:
  -h, --help           显示帮助信息
  -s, --server <host>  服务器地址 (默认: 127.0.0.1)
  -p, --port <port>    服务器端口 (默认: 20000)
  -i, --id <id>        查询的用户ID (默认: 123)
  -n, --num <num>      性能测试的迭代次数 (默认: 100)
  -t, --test <type>    测试类型: age, name, batch, perf, all (默认: all)
```

## 💡 使用示例

### 示例1: 运行所有测试

```bash
./bin/test_sniff_rpc_client
```

**输出示例：**
```
========================================
TinyRPC Protocol Sniffer Client Test
========================================
Server: 127.0.0.1:20000
Protocol: TinyPB (Binary)
========================================

========================================
Test 1: Query Age (TinyPB RPC)
========================================
→ Sending request: req_no: 1001 id: 123
✓ RPC call succeeded!
  Response: ret_code: 0 res_info: "OK" req_no: 1001 id: 123 age: 100100234
  User ID: 123
  User Age: 100100234

========================================
Test 2: Query Name (TinyPB RPC)
========================================
→ Sending request: req_no: 1002 id: 123 type: 1
✓ RPC call succeeded!
  Response: ret_code: 0 res_info: "OK" req_no: 1002 id: 123 name: "TinyPB_User_123"
  User ID: 123
  User Name: TinyPB_User_123

========================================
Batch Test: Multiple RPC Calls
========================================

[Test 1/5] Query age for user 1... OK (age=100100112)
[Test 2/5] Query age for user 2... OK (age=100100113)
[Test 3/5] Query age for user 3... OK (age=100100114)
[Test 4/5] Query age for user 4... OK (age=100100115)
[Test 5/5] Query age for user 5... OK (age=100100116)

Summary:
  Total: 5
  Success: 5

========================================
✓ All tests passed!
========================================
```

### 示例2: 测试指定用户

```bash
./bin/test_sniff_rpc_client -t age -i 456
```

### 示例3: 批量测试

```bash
./bin/test_sniff_rpc_client -t batch
```

### 示例4: 性能测试

```bash
# 1000次RPC调用的性能测试
./bin/test_sniff_rpc_client -t perf -n 1000
```

**性能测试输出示例：**
```
========================================
Performance Test
========================================
Running 1000 RPC calls...

Results:
  Total calls: 1000
  Successful: 1000
  Failed: 0
  Total time: 523 ms
  Average time: 0.523 ms/call
  QPS: 1912
```

### 示例5: 连接到不同服务器

```bash
# 连接到远程服务器
./bin/test_sniff_rpc_client -s 192.168.1.100 -p 20000
```

## 🔍 测试内容说明

### Test 1: Query Age (查询年龄)

- **方法**: `QueryService.query_age`
- **请求**: `queryAgeReq { id, req_no }`
- **响应**: `queryAgeRes { ret_code, res_info, id, age }`
- **测试内容**: 验证RPC调用成功，返回用户年龄

### Test 2: Query Name (查询姓名)

- **方法**: `QueryService.query_name`
- **请求**: `queryNameReq { id, req_no, type }`
- **响应**: `queryNameRes { ret_code, res_info, id, name }`
- **测试内容**: 验证RPC调用成功，返回用户姓名

### Batch Test (批量测试)

- **内容**: 连续发送5个RPC请求
- **目的**: 测试服务器处理多个请求的能力
- **输出**: 每个请求的成功/失败状态和统计信息

### Performance Test (性能测试)

- **内容**: 发送指定数量的RPC请求
- **度量指标**:
  - 总调用次数
  - 成功/失败次数
  - 总耗时
  - 平均响应时间
  - QPS (每秒请求数)

## 📊 理解输出

### 成功响应

```
✓ RPC call succeeded!
  Response: ret_code: 0 res_info: "OK" req_no: 1001 id: 123 age: 100100234
  User ID: 123
  User Age: 100100234
```

- `✓` 表示RPC调用成功
- `ret_code: 0` 表示业务逻辑执行成功
- `res_info: "OK"` 是业务返回的信息
- 后续是具体的业务数据

### 失败响应（框架错误）

```
✗ RPC call failed!
  Error Code: 10000001
  Error Info: connect error, peer closed
```

- `✗` 表示RPC调用失败
- `Error Code` 是框架级错误码
- `Error Info` 是详细错误信息

### 失败响应（业务错误）

```
✗ Business logic error!
  Return Code: 100
  Return Info: User not found
```

- RPC调用成功，但业务逻辑返回错误
- `Return Code` 是业务错误码
- `Return Info` 是业务错误信息

## 🎯 常见测试场景

### 场景1: 验证服务器正常运行

```bash
./bin/test_sniff_rpc_client -t age
```

如果成功，说明服务器正常运行且TinyPB协议工作正常。

### 场景2: 压力测试

```bash
# 10000次调用测试
./bin/test_sniff_rpc_client -t perf -n 10000
```

观察QPS和成功率，评估服务器性能。

### 场景3: 调试特定用户

```bash
./bin/test_sniff_rpc_client -i 999
```

查询特定用户的信息，用于调试。

### 场景4: 验证协议嗅探

```bash
# 同时运行HTTP测试和RPC测试
# Terminal 1: HTTP测试
curl 'http://localhost:20000/qps?id=123'

# Terminal 2: RPC测试
./bin/test_sniff_rpc_client -t age

# 两个都应该成功，证明协议嗅探工作正常
```

## 🔧 故障排查

### 问题1: 连接失败

```
✗ RPC call failed!
  Error Code: 10000001
  Error Info: connect error, peer closed
```

**解决方案:**
1. 检查服务器是否启动: `ps aux | grep test_sniff_server`
2. 检查端口是否正确: `netstat -tuln | grep 20000`
3. 检查防火墙设置

### 问题2: 超时

```
✗ RPC call failed!
  Error Code: 10000007
  Error Info: RPC call timeout
```

**解决方案:**
1. 检查服务器负载
2. 增加超时时间（修改代码中的`SetTimeout`）
3. 检查网络延迟

### 问题3: 所有请求都失败

**检查步骤:**
1. 验证服务器日志: `tail -f bin/test_sniff_server_*.log`
2. 使用tcpdump抓包: `tcpdump -i lo -X port 20000`
3. 确认协议类型正确（应该是TinyPB）

## 📈 性能基准

在标准测试环境（虚拟机，4核CPU，6GB内存）：

| 指标 | 值 |
|------|-----|
| 单次调用延迟 | 0.5-2 ms |
| QPS (单连接) | 500-2000 |
| 成功率 | > 99.9% |

## 🛠️ 自定义测试

### 修改测试代码

编辑 `testcases/test_sniff_rpc_client.cc`:

```cpp
// 添加新的测试函数
bool test_my_custom(tinyrpc::IPAddress::ptr addr) {
  printTitle("Custom Test");
  
  // 你的测试代码
  tinyrpc::TinyPbRpcChannel channel(addr);
  // ...
  
  return true;
}

// 在main函数中调用
int main() {
  // ...
  test_my_custom(addr);
  // ...
}
```

### 重新编译

```bash
make bin/test_sniff_rpc_client
```

## 🔗 与HTTP测试对比

| 特性 | HTTP测试 (curl) | RPC测试 (本客户端) |
|------|----------------|-------------------|
| 协议 | HTTP (文本) | TinyPB (二进制) |
| 使用方式 | `curl 'http://...'` | `./bin/test_sniff_rpc_client` |
| 数据大小 | ~180字节 | ~35字节 |
| 性能 | 较慢 | 较快 |
| 易用性 | 简单 | 需要编译 |
| 类型安全 | 无 | 有（Protobuf） |

**建议：**
- 开发调试: 使用curl (HTTP)
- 性能测试: 使用本客户端 (TinyPB)
- 生产环境: 使用TinyPB协议

## 📝 完整测试流程

```bash
# 1. 编译项目
cd /home/ldh/project/MyRPC
make -j4

# 2. 启动服务器
./run_sniff_server.sh

# 3. 等待服务器启动 (1-2秒)
sleep 2

# 4. 运行HTTP测试（验证HTTP协议）
curl 'http://localhost:20000/qps?id=123'

# 5. 运行RPC测试（验证TinyPB协议）
./bin/test_sniff_rpc_client

# 6. 性能测试
./bin/test_sniff_rpc_client -t perf -n 5000

# 7. 查看日志
tail -f bin/test_sniff_server_*_app_*.log

# 8. 停止服务器
pkill -f test_sniff_server
```

## 🎉 总结

这个RPC客户端测试工具提供了：

✅ 完整的RPC功能测试  
✅ 批量测试支持  
✅ 性能测试和QPS统计  
✅ 详细的错误信息  
✅ 灵活的命令行参数  
✅ 彩色输出，易于阅读  

使用这个工具，你可以全面验证TinyRPC服务器的功能和性能！

---

**提示**: 查看服务器端代码 `testcases/test_sniff_server.cc` 了解具体的业务逻辑实现。

