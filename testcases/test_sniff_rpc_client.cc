#include <iostream>
#include <memory>
#include <google/protobuf/service.h>
#include "tinyrpc/net/tinypb/tinypb_rpc_channel.h"
#include "tinyrpc/net/tinypb/tinypb_rpc_controller.h"
#include "tinyrpc/net/net_address.h"
#include "test_tinypb_server.pb.h"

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

// 测试 query_age 方法
bool test_query_age(tinyrpc::IPAddress::ptr addr, int user_id) {
  printTitle("Test 1: Query Age (TinyPB RPC)");
  
  // 创建RPC通道
  tinyrpc::TinyPbRpcChannel channel(addr);
  QueryService_Stub stub(&channel);
  
  // 创建控制器（设置超时时间）
  tinyrpc::TinyPbRpcController controller;
  controller.SetTimeout(5000);  // 5秒超时
  
  // 创建请求和响应
  queryAgeReq request;
  request.set_id(user_id);
  request.set_req_no(1001);
  
  queryAgeRes response;
  
  // 发送请求
  printInfo("Sending request: " + request.ShortDebugString());
  stub.query_age(&controller, &request, &response, nullptr);
  
  // 检查错误
  if (controller.ErrorCode() != 0) {
    printError("RPC call failed!");
    std::cout << "  Error Code: " << controller.ErrorCode() << std::endl;
    std::cout << "  Error Info: " << controller.ErrorText() << std::endl;
    return false;
  }
  
  // 检查业务返回码
  if (response.ret_code() != 0) {
    printError("Business logic error!");
    std::cout << "  Return Code: " << response.ret_code() << std::endl;
    std::cout << "  Return Info: " << response.res_info() << std::endl;
    return false;
  }
  
  // 成功
  printSuccess("RPC call succeeded!");
  std::cout << "  Response: " << response.ShortDebugString() << std::endl;
  std::cout << "  User ID: " << response.id() << std::endl;
  std::cout << "  User Age: " << response.age() << std::endl;
  
  return true;
}

// 测试 query_name 方法
bool test_query_name(tinyrpc::IPAddress::ptr addr, int user_id) {
  printTitle("Test 2: Query Name (TinyPB RPC)");
  
  tinyrpc::TinyPbRpcChannel channel(addr);
  QueryService_Stub stub(&channel);
  
  tinyrpc::TinyPbRpcController controller;
  controller.SetTimeout(5000);
  
  queryNameReq request;
  request.set_id(user_id);
  request.set_req_no(1002);
  request.set_type(1);
  
  queryNameRes response;
  
  printInfo("Sending request: " + request.ShortDebugString());
  stub.query_name(&controller, &request, &response, nullptr);
  
  if (controller.ErrorCode() != 0) {
    printError("RPC call failed!");
    std::cout << "  Error Code: " << controller.ErrorCode() << std::endl;
    std::cout << "  Error Info: " << controller.ErrorText() << std::endl;
    return false;
  }
  
  if (response.ret_code() != 0) {
    printError("Business logic error!");
    std::cout << "  Return Code: " << response.ret_code() << std::endl;
    std::cout << "  Return Info: " << response.res_info() << std::endl;
    return false;
  }
  
  printSuccess("RPC call succeeded!");
  std::cout << "  Response: " << response.ShortDebugString() << std::endl;
  std::cout << "  User ID: " << response.id() << std::endl;
  std::cout << "  User Name: " << response.name() << std::endl;
  
  return true;
}

// 批量测试
void batch_test(tinyrpc::IPAddress::ptr addr) {
  printTitle("Batch Test: Multiple RPC Calls");
  
  int success_count = 0;
  int fail_count = 0;
  int total = 5;
  
  for (int i = 1; i <= total; i++) {
    tinyrpc::TinyPbRpcChannel channel(addr);
    QueryService_Stub stub(&channel);
    
    tinyrpc::TinyPbRpcController controller;
    controller.SetTimeout(5000);
    
    queryAgeReq request;
    request.set_id(i);
    request.set_req_no(2000 + i);
    
    queryAgeRes response;
    
    std::cout << YELLOW << "\n[Test " << i << "/" << total << "] " << RESET;
    std::cout << "Query age for user " << i << "... ";
    
    stub.query_age(&controller, &request, &response, nullptr);
    
    if (controller.ErrorCode() == 0 && response.ret_code() == 0) {
      std::cout << GREEN << "OK" << RESET << " (age=" << response.age() << ")" << std::endl;
      success_count++;
    } else {
      std::cout << RED << "FAIL" << RESET << std::endl;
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
  
  std::cout << "Running " << iterations << " RPC calls..." << std::endl;
  
  auto start = std::chrono::high_resolution_clock::now();
  
  int success = 0;
  for (int i = 0; i < iterations; i++) {
    tinyrpc::TinyPbRpcChannel channel(addr);
    QueryService_Stub stub(&channel);
    
    tinyrpc::TinyPbRpcController controller;
    controller.SetTimeout(5000);
    
    queryAgeReq request;
    request.set_id(i % 1000);
    request.set_req_no(3000 + i);
    
    queryAgeRes response;
    stub.query_age(&controller, &request, &response, nullptr);
    
    if (controller.ErrorCode() == 0) {
      success++;
    }
  }
  
  auto end = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  
  std::cout << "\n" << CYAN << "Results:" << RESET << std::endl;
  std::cout << "  Total calls: " << iterations << std::endl;
  std::cout << "  Successful: " << success << std::endl;
  std::cout << "  Failed: " << (iterations - success) << std::endl;
  std::cout << "  Total time: " << duration.count() << " ms" << std::endl;
  std::cout << "  Average time: " << (duration.count() / (double)iterations) << " ms/call" << std::endl;
  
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
  std::cout << "  -t, --test <type>    Test type: age, name, batch, perf, all (default: all)" << std::endl;
  std::cout << "\nExamples:" << std::endl;
  std::cout << "  " << program << "                    # Run all tests" << std::endl;
  std::cout << "  " << program << " -t age -i 456     # Test query_age with ID 456" << std::endl;
  std::cout << "  " << program << " -t perf -n 1000   # Performance test with 1000 calls" << std::endl;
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
  std::cout << CYAN << "TinyRPC Protocol Sniffer Client Test" << RESET << std::endl;
  std::cout << CYAN << "========================================" << RESET << std::endl;
  std::cout << "Server: " << addr->toString() << std::endl;
  std::cout << "Protocol: TinyPB (Binary)" << std::endl;
  std::cout << CYAN << "========================================" << RESET << std::endl;
  
  bool all_success = true;
  
  try {
    if (test_type == "age" || test_type == "all") {
      if (!test_query_age(addr, user_id)) {
        all_success = false;
      }
    }
    
    if (test_type == "name" || test_type == "all") {
      if (!test_query_name(addr, user_id)) {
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

