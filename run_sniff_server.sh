#!/bin/bash

# TinyRPC Protocol Sniffer Server Startup Script
# Usage: ./run_sniff_server.sh

PROJECT_ROOT=$(cd "$(dirname "$0")" && pwd)
BIN_DIR="$PROJECT_ROOT/bin"
CONF_DIR="$PROJECT_ROOT/conf"
LOG_DIR="$PROJECT_ROOT/bin"

SERVER_BIN="$BIN_DIR/test_sniff_server"
CONFIG_FILE="$CONF_DIR/test_sniff_server.xml"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo "========================================"
echo "TinyRPC Protocol Sniffer Server"
echo "========================================"

# 检查可执行文件是否存在
if [ ! -f "$SERVER_BIN" ]; then
    echo -e "${RED}Error: Server binary not found at $SERVER_BIN${NC}"
    echo -e "${YELLOW}Please compile first: make bin/test_sniff_server${NC}"
    exit 1
fi

# 检查配置文件是否存在
if [ ! -f "$CONFIG_FILE" ]; then
    echo -e "${RED}Error: Config file not found at $CONFIG_FILE${NC}"
    exit 1
fi

# 检查是否已经在运行
PID=$(pgrep -f "test_sniff_server.*test_sniff_server.xml")
if [ ! -z "$PID" ]; then
    echo -e "${YELLOW}Warning: Server is already running (PID: $PID)${NC}"
    read -p "Do you want to stop it and restart? (y/n): " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        echo "Stopping existing server..."
        kill $PID
        sleep 1
    else
        echo "Exiting..."
        exit 0
    fi
fi

# 读取配置文件中的端口
PORT=$(grep -oP '<port>\K[^<]+' "$CONFIG_FILE")
if [ -z "$PORT" ]; then
    PORT="20000"
fi

echo ""
echo "Configuration:"
echo "  - Binary: $SERVER_BIN"
echo "  - Config: $CONFIG_FILE"
echo "  - Port: $PORT"
echo "  - Log Dir: $LOG_DIR"
echo ""

echo "Starting server..."
nohup "$SERVER_BIN" "$CONFIG_FILE" > "$LOG_DIR/sniff_server_output.log" 2>&1 &
SERVER_PID=$!

# 等待一下，确保服务器启动
sleep 1

# 检查服务器是否成功启动
if ps -p $SERVER_PID > /dev/null; then
    echo -e "${GREEN}✓ Server started successfully!${NC}"
    echo "  PID: $SERVER_PID"
    echo ""
    echo "========================================"
    echo "Server is ready to accept requests!"
    echo "========================================"
    echo ""
    echo "Test HTTP protocol:"
    echo -e "  ${YELLOW}curl 'http://localhost:$PORT/qps?id=123'${NC}"
    echo -e "  ${YELLOW}curl 'http://localhost:$PORT/info'${NC}"
    echo ""
    echo "Test TinyPB protocol:"
    echo -e "  ${YELLOW}./bin/test_tinypb_server_client${NC}"
    echo ""
    echo "View logs:"
    echo -e "  ${YELLOW}tail -f $LOG_DIR/test_sniff_server_*.log${NC}"
    echo -e "  ${YELLOW}tail -f $LOG_DIR/sniff_server_output.log${NC}"
    echo ""
    echo "Stop server:"
    echo -e "  ${YELLOW}kill $SERVER_PID${NC}"
    echo -e "  ${YELLOW}or use: pkill -f test_sniff_server${NC}"
    echo "========================================"
else
    echo -e "${RED}✗ Failed to start server!${NC}"
    echo "Check logs for details:"
    echo "  tail -f $LOG_DIR/sniff_server_output.log"
    exit 1
fi

