#include <iostream>
#include <memory>
#include <sstream>
#include <chrono>
#include <map>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include "tinyrpc/net/net_address.h"

// 颜色输出
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"

void printTitle(const std::string& title) {
  std::cout << "\n" << CYAN << "========================================" << RESET << std::endl;
  std::cout << CYAN << title << RESET << std::endl;
  std::cout << CYAN << "========================================" << RESET << std::endl;
}

void printSuccess(const std::string& msg) {
  std::cout << GREEN << "✓ " << msg << RESET << std::endl;
}

void printError(const std::string& msg) {
  std::cout << RED << "✗ " << msg << RESET << std::endl;
}

void printInfo(const std::string& msg) {
  std::cout << BLUE << "→ " << msg << RESET << std::endl;
}

// HTTP客户端类
class HttpClient {
 public:
  HttpClient(const std::string& host, int port) 
      : m_host(host), m_port(port), m_socket(-1) {}
  
  ~HttpClient() {
    if (m_socket >= 0) {
      close(m_socket);
    }
  }
  
  bool connect() {
    m_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_socket < 0) {
      printError("Failed to create socket");
      return false;
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(m_port);
    
    if (inet_pton(AF_INET, m_host.c_str(), &server_addr.sin_addr) <= 0) {
      printError("Invalid address or address not supported");
      return false;
    }
    
    if (::connect(m_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
      printError("Connection failed: " + std::string(strerror(errno)));
      return false;
    }
    
    return true;
  }
  
  bool sendRequest(const std::string& method, const std::string& path, 
                   const std::map<std::string, std::string>& query_params = {}) {
    std::ostringstream request;
    
    // 构建查询字符串
    std::string query_string;
    if (!query_params.empty()) {
      bool first = true;
      for (const auto& param : query_params) {
        if (!first) query_string += "&";
        query_string += param.first + "=" + param.second;
        first = false;
      }
    }
    
    std::string full_path = path;
    if (!query_string.empty()) {
      full_path += "?" + query_string;
    }
    
    // 构建HTTP请求
    request << method << " " << full_path << " HTTP/1.1\r\n";
    request << "Host: " << m_host << ":" << m_port << "\r\n";
    request << "User-Agent: TinyRPC-HTTP-Client/1.0\r\n";
    request << "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n";
    request << "Connection: close\r\n";
    request << "\r\n";
    
    std::string request_str = request.str();
    printInfo("Sending HTTP request:\n" + request_str);
    
    ssize_t sent = send(m_socket, request_str.c_str(), request_str.length(), 0);
    if (sent < 0) {
      printError("Failed to send request: " + std::string(strerror(errno)));
      return false;
    }
    
    return true;
  }
  
  bool receiveResponse(std::string& response) {
    char buffer[4096];
    response.clear();
    
    while (true) {
      ssize_t received = recv(m_socket, buffer, sizeof(buffer) - 1, 0);
      if (received < 0) {
        printError("Failed to receive response: " + std::string(strerror(errno)));
        return false;
      }
      if (received == 0) {
        break;  // 连接关闭
      }
      buffer[received] = '\0';
      response += std::string(buffer, received);
      
      // 如果收到完整的HTTP响应，可以提前退出
      // 简单检查：如果有Content-Length，可以根据它判断
      if (response.find("\r\n\r\n") != std::string::npos) {
        // 检查是否有Content-Length
        size_t content_length_pos = response.find("Content-Length:");
        if (content_length_pos != std::string::npos) {
          size_t header_end = response.find("\r\n\r\n");
          size_t body_start = header_end + 4;
          int content_length = 0;
          std::string length_str = response.substr(
              content_length_pos + 15, 
              response.find("\r\n", content_length_pos) - content_length_pos - 15);
          content_length = std::atoi(length_str.c_str());
          if (response.length() - body_start >= (size_t)content_length) {
            break;  // 已收到完整响应
          }
        } else {
          // 没有Content-Length，可能是Connection: close，继续接收直到关闭
          // 但为了简化，这里假设短响应已经完整
          if (response.length() > 512) {  // 假设超过512字节可能不完整
            continue;
          }
          break;
        }
      }
    }
    
    return true;
  }
  
  int parseStatusCode(const std::string& response) {
    size_t first_space = response.find(' ');
    if (first_space == std::string::npos) {
      return -1;
    }
    size_t second_space = response.find(' ', first_space + 1);
    if (second_space == std::string::npos) {
      return -1;
    }
    std::string status_str = response.substr(first_space + 1, second_space - first_space - 1);
    return std::atoi(status_str.c_str());
  }
  
  std::string extractBody(const std::string& response) {
    size_t body_start = response.find("\r\n\r\n");
    if (body_start == std::string::npos) {
      return "";
    }
    return response.substr(body_start + 4);
  }

 private:
  std::string m_host;
  int m_port;
  int m_socket;
};

// 测试 /qps 端点
bool test_qps_endpoint(tinyrpc::IPAddress::ptr addr, int user_id) {
  printTitle("Test 1: HTTP GET /qps Endpoint");
  
  HttpClient client(addr->toString(), addr->getPort());
  
  if (!client.connect()) {
    return false;
  }
  
  std::map<std::string, std::string> query_params;
  query_params["id"] = std::to_string(user_id);
  
  if (!client.sendRequest("GET", "/qps", query_params)) {
    return false;
  }
  
  std::string response;
  if (!client.receiveResponse(response)) {
    return false;
  }
  
  int status_code = client.parseStatusCode(response);
  std::string body = client.extractBody(response);
  
  if (status_code != 200) {
    printError("HTTP status code is not 200, got: " + std::to_string(status_code));
    std::cout << "  Response body: " << body.substr(0, 200) << std::endl;
    return false;
  }
  
  printSuccess("HTTP request succeeded!");
  std::cout << "  Status Code: " << status_code << std::endl;
  std::cout << "  Response Body (first 300 chars): " << body.substr(0, 300) << std::endl;
  
  // 检查响应中是否包含预期的内容
  if (body.find("id") != std::string::npos || 
      body.find("QPSHttpServlet") != std::string::npos ||
      body.find("Success") != std::string::npos) {
    printSuccess("Response contains expected content");
  }
  
  return true;
}

// 测试 /info 端点
bool test_info_endpoint(tinyrpc::IPAddress::ptr addr) {
  printTitle("Test 2: HTTP GET /info Endpoint");
  
  HttpClient client(addr->toString(), addr->getPort());
  
  if (!client.connect()) {
    return false;
  }
  
  if (!client.sendRequest("GET", "/info")) {
    return false;
  }
  
  std::string response;
  if (!client.receiveResponse(response)) {
    return false;
  }
  
  int status_code = client.parseStatusCode(response);
  std::string body = client.extractBody(response);
  
  if (status_code != 200) {
    printError("HTTP status code is not 200, got: " + std::to_string(status_code));
    std::cout << "  Response body: " << body.substr(0, 200) << std::endl;
    return false;
  }
  
  printSuccess("HTTP request succeeded!");
  std::cout << "  Status Code: " << status_code << std::endl;
  std::cout << "  Response Body (first 400 chars): " << body.substr(0, 400) << std::endl;
  
  // 检查响应中是否包含服务器信息
  if (body.find("Protocol Sniffer") != std::string::npos ||
      body.find("HTTP") != std::string::npos ||
      body.find("TinyPB") != std::string::npos) {
    printSuccess("Response contains server info");
  }
  
  return true;
}

// 批量测试
void batch_test(tinyrpc::IPAddress::ptr addr) {
  printTitle("Batch Test: Multiple HTTP Requests");
  
  int success_count = 0;
  int fail_count = 0;
  int total = 5;
  
  for (int i = 1; i <= total; i++) {
    HttpClient client(addr->toString(), addr->getPort());
    
    std::cout << YELLOW << "\n[Test " << i << "/" << total << "] " << RESET;
    std::cout << "GET /qps?id=" << i << "... ";
    
    if (client.connect()) {
      std::map<std::string, std::string> query_params;
      query_params["id"] = std::to_string(i);
      
      if (client.sendRequest("GET", "/qps", query_params)) {
        std::string response;
        if (client.receiveResponse(response)) {
          int status_code = client.parseStatusCode(response);
          if (status_code == 200) {
            std::cout << GREEN << "OK" << RESET << std::endl;
            success_count++;
          } else {
            std::cout << RED << "FAIL (status=" << status_code << ")" << RESET << std::endl;
            fail_count++;
          }
        } else {
          std::cout << RED << "FAIL (recv error)" << RESET << std::endl;
          fail_count++;
        }
      } else {
        std::cout << RED << "FAIL (send error)" << RESET << std::endl;
        fail_count++;
      }
    } else {
      std::cout << RED << "FAIL (connect error)" << RESET << std::endl;
      fail_count++;
    }
  }
  
  std::cout << "\n" << CYAN << "Summary:" << RESET << std::endl;
  std::cout << "  Total: " << total << std::endl;
  std::cout << "  " << GREEN << "Success: " << success_count << RESET << std::endl;
  if (fail_count > 0) {
    std::cout << "  " << RED << "Failed: " << fail_count << RESET << std::endl;
  }
}

// 性能测试
void performance_test(tinyrpc::IPAddress::ptr addr, int iterations) {
  printTitle("Performance Test");
  
  std::cout << "Running " << iterations << " HTTP requests..." << std::endl;
  
  auto start = std::chrono::high_resolution_clock::now();
  
  int success = 0;
  for (int i = 0; i < iterations; i++) {
    HttpClient client(addr->toString(), addr->getPort());
    
    if (client.connect()) {
      std::map<std::string, std::string> query_params;
      query_params["id"] = std::to_string(i % 1000);
      
      if (client.sendRequest("GET", "/qps", query_params)) {
        std::string response;
        if (client.receiveResponse(response)) {
          int status_code = client.parseStatusCode(response);
          if (status_code == 200) {
            success++;
          }
        }
      }
    }
  }
  
  auto end = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  
  std::cout << "\n" << CYAN << "Results:" << RESET << std::endl;
  std::cout << "  Total requests: " << iterations << std::endl;
  std::cout << "  Successful: " << success << std::endl;
  std::cout << "  Failed: " << (iterations - success) << std::endl;
  std::cout << "  Total time: " << duration.count() << " ms" << std::endl;
  if (iterations > 0) {
    std::cout << "  Average time: " << (duration.count() / (double)iterations) << " ms/request" << std::endl;
  }
  
  if (duration.count() > 0) {
    double qps = (iterations * 1000.0) / duration.count();
    std::cout << "  " << GREEN << "QPS: " << (int)qps << RESET << std::endl;
  }
}

void print_usage(const char* program) {
  std::cout << "Usage: " << program << " [options]\n" << std::endl;
  std::cout << "Options:" << std::endl;
  std::cout << "  -h, --help           Show this help message" << std::endl;
  std::cout << "  -s, --server <host>  Server host (default: 127.0.0.1)" << std::endl;
  std::cout << "  -p, --port <port>    Server port (default: 20000)" << std::endl;
  std::cout << "  -i, --id <id>        User ID to query (default: 123)" << std::endl;
  std::cout << "  -n, --num <num>      Number of iterations for perf test (default: 100)" << std::endl;
  std::cout << "  -t, --test <type>    Test type: qps, info, batch, perf, all (default: all)" << std::endl;
  std::cout << "\nExamples:" << std::endl;
  std::cout << "  " << program << "                    # Run all tests" << std::endl;
  std::cout << "  " << program << " -t qps -i 456     # Test /qps endpoint with ID 456" << std::endl;
  std::cout << "  " << program << " -t info            # Test /info endpoint" << std::endl;
  std::cout << "  " << program << " -t perf -n 1000   # Performance test with 1000 requests" << std::endl;
}

int main(int argc, char* argv[]) {
  // 默认参数
  std::string host = "127.0.0.1";
  int port = 20000;
  int user_id = 123;
  int iterations = 100;
  std::string test_type = "all";
  
  // 解析命令行参数
  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      print_usage(argv[0]);
      return 0;
    } else if (arg == "-s" || arg == "--server") {
      if (i + 1 < argc) host = argv[++i];
    } else if (arg == "-p" || arg == "--port") {
      if (i + 1 < argc) port = std::atoi(argv[++i]);
    } else if (arg == "-i" || arg == "--id") {
      if (i + 1 < argc) user_id = std::atoi(argv[++i]);
    } else if (arg == "-n" || arg == "--num") {
      if (i + 1 < argc) iterations = std::atoi(argv[++i]);
    } else if (arg == "-t" || arg == "--test") {
      if (i + 1 < argc) test_type = argv[++i];
    }
  }
  
  // 创建地址
  tinyrpc::IPAddress::ptr addr = std::make_shared<tinyrpc::IPAddress>(host, port);
  
  std::cout << CYAN << "========================================" << RESET << std::endl;
  std::cout << CYAN << "TinyRPC HTTP Client Test" << RESET << std::endl;
  std::cout << CYAN << "========================================" << RESET << std::endl;
  std::cout << "Server: " << addr->toString() << std::endl;
  std::cout << "Protocol: HTTP/1.1" << std::endl;
  std::cout << CYAN << "========================================" << RESET << std::endl;
  
  bool all_success = true;
  
  try {
    if (test_type == "qps" || test_type == "all") {
      if (!test_qps_endpoint(addr, user_id)) {
        all_success = false;
      }
    }
    
    if (test_type == "info" || test_type == "all") {
      if (!test_info_endpoint(addr)) {
        all_success = false;
      }
    }
    
    if (test_type == "batch" || test_type == "all") {
      batch_test(addr);
    }
    
    if (test_type == "perf") {
      performance_test(addr, iterations);
    }
    
    // 最终总结
    std::cout << "\n" << CYAN << "========================================" << RESET << std::endl;
    if (all_success) {
      printSuccess("All tests passed!");
    } else {
      printError("Some tests failed!");
    }
    std::cout << CYAN << "========================================" << RESET << std::endl;
    
  } catch (const std::exception& e) {
    printError("Exception occurred: " + std::string(e.what()));
    return 1;
  }
  
  return all_success ? 0 : 1;
}

