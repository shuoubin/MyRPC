#!/bin/bash

# 协议检测演示脚本

echo "========================================"
echo "协议检测原理演示"
echo "========================================"
echo ""

echo "1️⃣  HTTP 请求的实际数据包"
echo "----------------------------------------"
echo "当你使用 http:// 访问时，发送的是："
echo ""
cat << 'EOF'
GET /qps?id=123 HTTP/1.1
Host: 127.0.0.1:20000
User-Agent: curl/8.5.0
Accept: */*

EOF
echo "👆 首字节是 'G' (0x47)"
echo "👆 前4字节是 \"GET \""
echo "👆 服务器检测结果: HTTP协议 ✓"
echo ""

echo "2️⃣  TinyPB RPC 请求的实际数据包"
echo "----------------------------------------"
echo "当RPC客户端调用时，发送的是："
echo ""
echo "十六进制: 02 00 00 49 00 00 00 20 31 32 33 34 35 36 ..."
echo "          ^^"
echo "          ||"
echo "          |+--- 这是0x02 (PB_START魔数)"
echo "          +---- 首字节"
echo ""
echo "👆 首字节是 0x02 (不可见字符)"
echo "👆 服务器检测结果: TinyPB协议 ✓"
echo ""

echo "3️⃣  实际测试"
echo "----------------------------------------"

# 测试HTTP
echo "📡 发送HTTP请求..."
HTTP_RESPONSE=$(curl -s 'http://127.0.0.1:20000/qps?id=999' 2>&1)
if echo "$HTTP_RESPONSE" | grep -q "QPSHttpServlet"; then
    echo "✅ HTTP协议被正确识别并处理"
    echo "   响应: ${HTTP_RESPONSE:0:80}..."
else
    echo "❌ HTTP请求失败"
fi
echo ""

# 测试TinyPB RPC
echo "📡 发送TinyPB RPC请求..."
RPC_OUTPUT=$(/home/ldh/project/MyRPC/bin/test_sniff_rpc_client -s 127.0.0.1 -p 20000 -t age 2>&1)
if echo "$RPC_OUTPUT" | grep -q "RPC call succeeded"; then
    echo "✅ TinyPB协议被正确识别并处理"
    echo "   响应: User Age: $(echo "$RPC_OUTPUT" | grep "User Age" | awk '{print $NF}')"
else
    echo "❌ RPC请求失败"
fi
echo ""

echo "4️⃣  关键结论"
echo "----------------------------------------"
echo "✓ 协议检测与URL scheme (http://) 无关"
echo "✓ 检测依据是 TCP 数据流的首字节"
echo "✓ HTTP: 首字节是ASCII字符 (GET, POST, ...)"
echo "✓ TinyPB: 首字节是 0x02 魔数"
echo "✓ 同一个端口 (20000) 可以同时处理两种协议"
echo ""
echo "========================================"

