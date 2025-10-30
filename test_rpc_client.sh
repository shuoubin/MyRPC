#!/bin/bash

# TinyRPC Client Test Script
# 快速测试RPC客户端功能

PROJECT_ROOT=$(cd "$(dirname "$0")" && pwd)
CLIENT_BIN="$PROJECT_ROOT/bin/test_sniff_rpc_client"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo "========================================"
echo "TinyRPC Client Test"
echo "========================================"

# 检查客户端是否存在
if [ ! -f "$CLIENT_BIN" ]; then
    echo -e "${RED}Error: Client binary not found at $CLIENT_BIN${NC}"
    echo -e "${YELLOW}Please compile first: make bin/test_sniff_rpc_client${NC}"
    exit 1
fi

# 检查服务器是否运行
PORT="${1:-20000}"
if ! nc -z localhost $PORT 2>/dev/null; then
    echo -e "${RED}Error: Server is not running on port $PORT${NC}"
    echo "Please start the server first:"
    echo "  ./run_sniff_server.sh"
    exit 1
fi

echo -e "${GREEN}✓ Server is running on port $PORT${NC}"
echo ""

# 显示菜单
show_menu() {
    echo "Select test type:"
    echo "  1) All tests (推荐)"
    echo "  2) Query Age only"
    echo "  3) Query Name only"
    echo "  4) Batch test (5 calls)"
    echo "  5) Performance test (100 calls)"
    echo "  6) Performance test (1000 calls)"
    echo "  7) Custom test"
    echo "  0) Exit"
    echo ""
}

# 运行测试
run_test() {
    local test_type=$1
    local extra_args=$2
    
    echo ""
    echo -e "${BLUE}Running test...${NC}"
    echo "========================================"
    
    if [ -z "$extra_args" ]; then
        "$CLIENT_BIN" -t "$test_type" -p "$PORT"
    else
        "$CLIENT_BIN" $extra_args -p "$PORT"
    fi
    
    local exit_code=$?
    echo "========================================"
    
    if [ $exit_code -eq 0 ]; then
        echo -e "${GREEN}✓ Test completed successfully${NC}"
    else
        echo -e "${RED}✗ Test failed with exit code: $exit_code${NC}"
    fi
    
    echo ""
    read -p "Press Enter to continue..."
}

# 主循环
while true; do
    clear
    echo "========================================"
    echo "TinyRPC Client Test Menu"
    echo "========================================"
    echo "Server: localhost:$PORT"
    echo "========================================"
    echo ""
    show_menu
    
    read -p "Enter your choice [0-7]: " choice
    
    case $choice in
        1)
            run_test "all"
            ;;
        2)
            read -p "Enter user ID (default: 123): " user_id
            user_id=${user_id:-123}
            run_test "age" "-i $user_id"
            ;;
        3)
            read -p "Enter user ID (default: 123): " user_id
            user_id=${user_id:-123}
            run_test "name" "-i $user_id"
            ;;
        4)
            run_test "batch"
            ;;
        5)
            run_test "perf" "-n 100"
            ;;
        6)
            run_test "perf" "-n 1000"
            ;;
        7)
            echo "Custom test options:"
            read -p "  Test type (age/name/batch/perf/all): " test_type
            read -p "  User ID (default: 123): " user_id
            read -p "  Iterations for perf test (default: 100): " iterations
            
            test_type=${test_type:-all}
            user_id=${user_id:-123}
            iterations=${iterations:-100}
            
            run_test "$test_type" "-i $user_id -n $iterations"
            ;;
        0)
            echo "Exiting..."
            exit 0
            ;;
        *)
            echo -e "${RED}Invalid choice${NC}"
            sleep 1
            ;;
    esac
done

