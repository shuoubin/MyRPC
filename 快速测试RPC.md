# 🚀 快速测试RPC服务

## 一、启动服务器

```bash
cd /home/ldh/project/MyRPC

# 方式1: 使用启动脚本（推荐）
./run_sniff_server.sh

# 方式2: 直接运行
./bin/test_sniff_server ./conf/test_sniff_server.xml &
```

## 二、测试RPC调用

### 方法1: 使用测试脚本（最简单）

```bash
# 自动测试（会检查服务器是否运行）
./test_rpc_client.sh
```

### 方法2: 直接运行客户端（更多选项）

```bash
# 1. 运行所有测试
./bin/test_sniff_rpc_client

# 2. 只测试查询年龄
./bin/test_sniff_rpc_client -t age

# 3. 只测试查询姓名
./bin/test_sniff_rpc_client -t name

# 4. 批量测试
./bin/test_sniff_rpc_client -t batch

# 5. 性能测试（1000次调用）
./bin/test_sniff_rpc_client -t perf -n 1000

# 6. 测试指定用户ID
./bin/test_sniff_rpc_client -t age -i 456

# 7. 查看帮助
./bin/test_sniff_rpc_client --help
```

## 三、预期输出

### ✅ 成功输出示例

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
✓ All tests passed!
========================================
```

### ❌ 服务器未启动

```
✗ RPC call failed!
  Error Code: 10000001
  Error Info: connect error, peer closed

解决方案: 先启动服务器 ./run_sniff_server.sh
```

## 四、验证HTTP和RPC都工作

```bash
# Terminal 1: 测试HTTP协议
curl 'http://localhost:20000/qps?id=123'
# 输出: <html>...HTTP Protocol Detected...</html>

# Terminal 2: 测试TinyPB协议
./bin/test_sniff_rpc_client -t age
# 输出: ✓ RPC call succeeded!

# 两个都成功 = 协议嗅探工作正常！✅
```

## 五、性能对比测试

```bash
# HTTP性能测试（需要安装wrk）
wrk -c 100 -t 4 -d 10 'http://localhost:20000/qps?id=1'

# RPC性能测试
./bin/test_sniff_rpc_client -t perf -n 5000

# 对比QPS：RPC通常比HTTP快30-50%
```

## 六、常用调试命令

```bash
# 检查服务器是否运行
ps aux | grep test_sniff_server

# 检查端口
netstat -tuln | grep 20000

# 查看服务器日志
tail -f bin/test_sniff_server_*_app_*.log
tail -f bin/test_sniff_server_*_rpc_*.log

# 抓包查看协议
tcpdump -i lo -X -s 0 port 20000

# 停止服务器
pkill -f test_sniff_server
```

## 七、完整测试流程

```bash
# 1. 清理旧进程
pkill -f test_sniff_server

# 2. 启动服务器
./run_sniff_server.sh

# 3. 等待2秒
sleep 2

# 4. 测试HTTP
echo "Testing HTTP..."
curl 'http://localhost:20000/info'

# 5. 测试RPC
echo -e "\nTesting RPC..."
./bin/test_sniff_rpc_client -t age

# 6. 性能测试
echo -e "\nPerformance test..."
./bin/test_sniff_rpc_client -t perf -n 100

# 7. 查看结果
echo -e "\n✅ All tests completed!"
```

## 八、故障排查

| 问题 | 解决方案 |
|------|---------|
| 连接失败 | `ps aux \| grep test_sniff_server` 检查服务器 |
| 端口占用 | `netstat -tuln \| grep 20000` 检查端口 |
| 超时 | 增加timeout或检查服务器负载 |
| 编译失败 | `make clean && make -j4` 重新编译 |

## 九、下一步

现在你可以：

1. **修改业务逻辑**
   - 编辑 `testcases/test_sniff_server.cc`
   - 实现你自己的RPC方法

2. **添加新的RPC接口**
   - 修改 `testcases/test_tinypb_server.proto`
   - 运行 `protoc --cpp_out=./ test_tinypb_server.proto`
   - 实现新接口

3. **性能优化**
   - 参考之前的QPS优化文档
   - 调整配置参数

4. **集成到你的项目**
   - 使用TinyRPC框架开发你的微服务

## 🎉 总结

✅ 服务器同时支持HTTP和TinyPB  
✅ 客户端可以灵活测试  
✅ 完整的测试覆盖  
✅ 性能测试工具齐全  

享受使用TinyRPC！🚀

