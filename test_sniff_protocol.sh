#!/bin/bash

# TinyRPC Protocol Sniffer End-to-End Test

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

HOST="127.0.0.1"
PORT="20000"
HTTP_TIMEOUT=5
RPC_TIMEOUT=10

usage() {
  echo "Usage: $0 [-s host] [-p port]"
  echo "  -s host   Server host (default: 127.0.0.1)"
  echo "  -p port   Server port (default: 20000)"
}

while getopts ":s:p:h" opt; do
  case $opt in
    s) HOST="$OPTARG" ;;
    p) PORT="$OPTARG" ;;
    h) usage; exit 0 ;;
    \?) usage; exit 1 ;;
  esac
done

PROJECT_ROOT=$(cd "$(dirname "$0")" && pwd)
RPC_CLIENT="$PROJECT_ROOT/bin/test_sniff_rpc_client"

echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}Testing TinyRPC Protocol Sniffer Server${NC}"
echo -e "${CYAN}========================================${NC}"
echo "Server: $HOST:$PORT"
echo

# Check deps
if ! command -v curl >/dev/null 2>&1; then
  echo -e "${RED}curl not found. Please install curl.${NC}"; exit 1;
fi
if ! command -v nc >/dev/null 2>&1; then
  echo -e "${RED}nc (netcat) not found. Please install netcat.${NC}"; exit 1;
fi

# Check server
if ! nc -4 -z "$HOST" "$PORT" 2>/dev/null; then
  echo -e "${RED}✗ Server is NOT listening on $HOST:$PORT${NC}"
  echo "Start server: ./run_sniff_server.sh"
  exit 1
fi
echo -e "${GREEN}✓ Server is running${NC}"

echo
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}Test 1: HTTP Protocol${NC}"
echo -e "${CYAN}========================================${NC}"

echo -e "${BLUE}GET /qps?id=123${NC}"
HTTP_QPS=$(curl -s -m "$HTTP_TIMEOUT" "http://$HOST:$PORT/qps?id=123")
if echo "$HTTP_QPS" | grep -q "QPSHttpServlet Echo Success"; then
  echo -e "${GREEN}✓ /qps OK${NC}"
else
  echo -e "${RED}✗ /qps FAILED${NC}"
  [ -n "$HTTP_QPS" ] && echo "Response: ${HTTP_QPS:0:160}..." || echo "Response: <empty>"
fi

echo -e "${BLUE}GET /info${NC}"
HTTP_INFO=$(curl -s -m "$HTTP_TIMEOUT" "http://$HOST:$PORT/info")
if echo "$HTTP_INFO" | grep -q "Protocol Sniffer Server Info"; then
  echo -e "${GREEN}✓ /info OK${NC}"
else
  echo -e "${RED}✗ /info FAILED${NC}"
  [ -n "$HTTP_INFO" ] && echo "Response: ${HTTP_INFO:0:160}..." || echo "Response: <empty>"
fi

echo
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}Test 2: TinyPB RPC Protocol${NC}"
echo -e "${CYAN}========================================${NC}"

if [ -x "$RPC_CLIENT" ]; then
  echo -e "${BLUE}RPC: QueryService.query_age (id=123)${NC}"
  # Use timeout to avoid hanging
  CLIENT_OUT=$(timeout "$RPC_TIMEOUT" "$RPC_CLIENT" -s "$HOST" -p "$PORT" -t age 2>&1)
  if echo "$CLIENT_OUT" | grep -q "✓ RPC call succeeded"; then
    echo -e "${GREEN}✓ RPC age OK${NC}"
  else
    echo -e "${RED}✗ RPC age FAILED${NC}"
    echo "$CLIENT_OUT" | sed -n '1,40p'
  fi
else
  echo -e "${YELLOW}⚠ RPC client not found at $RPC_CLIENT${NC}"
  echo "Build it: make bin/test_sniff_rpc_client"
fi

echo
echo -e "${CYAN}========================================${NC}"
echo -e "${CYAN}Summary${NC}"
echo -e "${CYAN}========================================${NC}"
echo "HTTP /qps:    $( [ -n "$HTTP_QPS" ] && echo OK || echo FAIL )"
echo "HTTP /info:   $( [ -n "$HTTP_INFO" ] && echo OK || echo FAIL )"
if [ -x "$RPC_CLIENT" ]; then
  if echo "$CLIENT_OUT" | grep -q "✓ RPC call succeeded"; then
    echo "RPC query_age: OK"
  else
    echo "RPC query_age: FAIL"
  fi
fi

echo
echo -e "${YELLOW}Tips:${NC} If HTTP fails with empty reply, ensure server is running and protocol is Sniff in conf, and try:"
echo "  curl -v http://$HOST:$PORT/qps?id=1"
echo "  curl -v http://$HOST:$PORT/info"


