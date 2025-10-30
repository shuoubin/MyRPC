#include <google/protobuf/service.h>
#include <sstream>
#include "tinyrpc/comm/start.h"
#include "tinyrpc/net/http/http_request.h"
#include "tinyrpc/net/http/http_response.h"
#include "tinyrpc/net/http/http_servlet.h"
#include "tinyrpc/net/http/http_define.h"
#include "tinyrpc/net/tcp/tcp_server.h"
#include "tinyrpc/net/net_address.h"
#include "tinyrpc/comm/log.h"
#include "test_tinypb_server.pb.h"


const char* html = "<html><body><h1>Welcome to TinyRPC Protocol Sniffer!</h1><p>%s</p></body></html>";

// ============= HTTP Servlet =============
class QPSHttpServlet : public tinyrpc::HttpServlet {
 public:
  QPSHttpServlet() = default;
  ~QPSHttpServlet() = default;

  void handle(tinyrpc::HttpRequest* req, tinyrpc::HttpResponse* res) {
    AppDebugLog("QPSHttpServlet get request");
    setHttpCode(res, tinyrpc::HTTP_OK);
    setHttpContentType(res, "text/html;charset=utf-8");

    std::stringstream ss;
    ss << "HTTP Protocol Detected! QPSHttpServlet Echo Success!! Your id is," << req->m_query_maps["id"];
    char buf[512];
    sprintf(buf, html, ss.str().c_str());
    setHttpBody(res, std::string(buf));
    AppDebugLog(ss.str().c_str());
  }

  std::string getServletName() {
    return "QPSHttpServlet";
  }
};


class InfoHttpServlet : public tinyrpc::HttpServlet {
 public:
  InfoHttpServlet() = default;
  ~InfoHttpServlet() = default;

  void handle(tinyrpc::HttpRequest* req, tinyrpc::HttpResponse* res) {
    AppInfoLog("InfoHttpServlet get request");
    setHttpCode(res, tinyrpc::HTTP_OK);
    setHttpContentType(res, "text/html;charset=utf-8");

    std::stringstream ss;
    ss << "<h2>Protocol Sniffer Server Info</h2>";
    ss << "<p>This server supports both HTTP and TinyPB protocols automatically!</p>";
    ss << "<ul>";
    ss << "<li>HTTP endpoints: /qps, /info</li>";
    ss << "<li>TinyPB service: QueryService (query_name, query_age)</li>";
    ss << "</ul>";
    ss << "<p>The server automatically detects the protocol based on the first bytes of the request.</p>";
    
    char buf[1024];
    sprintf(buf, html, ss.str().c_str());
    setHttpBody(res, std::string(buf));
  }

  std::string getServletName() {
    return "InfoHttpServlet";
  }
};


// ============= TinyPB Service =============
class QueryServiceImpl : public QueryService {
 public:
  QueryServiceImpl() {}
  ~QueryServiceImpl() {}

  void query_name(google::protobuf::RpcController* controller,
                  const ::queryNameReq* request,
                  ::queryNameRes* response,
                  ::google::protobuf::Closure* done) {

    AppInfoLog("QueryServiceImpl.query_name called via TinyPB protocol, req={%s}", 
               request->ShortDebugString().c_str());

    response->set_ret_code(0);
    response->set_res_info("OK");
    response->set_req_no(request->req_no());
    response->set_id(request->id());
    response->set_name("TinyPB_User_" + std::to_string(request->id()));

    if (done) {
      done->Run();
    }

    AppInfoLog("QueryServiceImpl.query_name response={%s}", 
               response->ShortDebugString().c_str());
  }

  void query_age(google::protobuf::RpcController* controller,
                 const ::queryAgeReq* request,
                 ::queryAgeRes* response,
                 ::google::protobuf::Closure* done) {

    AppInfoLog("QueryServiceImpl.query_age called via TinyPB protocol, req={%s}", 
               request->ShortDebugString().c_str());

    response->set_ret_code(0);
    response->set_res_info("OK");
    response->set_req_no(request->req_no());
    response->set_id(request->id());
    response->set_age(18 + request->id());

    if (done) {
      done->Run();
    }

    AppInfoLog("QueryServiceImpl.query_age response={%s}", 
               response->ShortDebugString().c_str());
  }
};


int main(int argc, char* argv[]) {
  if (argc != 2) {
    printf("Start TinyRPC Protocol Sniffer Server Error!\n");
    printf("Usage: %s config.xml\n", argv[0]);
    printf("\nThis server automatically detects and supports both HTTP and TinyPB protocols.\n");
    printf("No need to run separate servers!\n");
    return 0;
  }

  // Initialize configuration
  tinyrpc::InitConfig(argv[1]);

  // Register HTTP Servlets
  REGISTER_HTTP_SERVLET("/qps", QPSHttpServlet);
  REGISTER_HTTP_SERVLET("/info", InfoHttpServlet);

  // Register TinyPB Service
  REGISTER_SERVICE(QueryServiceImpl);

  printf("======================================\n");
  printf("Protocol Sniffer Server Starting...\n");
  printf("======================================\n");
  printf("This server supports:\n");
  printf("  1. HTTP Protocol:\n");
  printf("     - curl 'http://localhost:PORT/qps?id=123'\n");
  printf("     - curl 'http://localhost:PORT/info'\n");
  printf("  2. TinyPB Protocol:\n");
  printf("     - QueryService.query_name\n");
  printf("     - QueryService.query_age\n");
  printf("\nProtocol is detected automatically!\n");
  printf("======================================\n\n");

  // Start RPC server (with protocol sniffing)
  tinyrpc::StartRpcServer();
  
  return 0;
}

