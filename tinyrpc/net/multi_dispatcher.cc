#include "tinyrpc/net/multi_dispatcher.h"
#include "tinyrpc/net/http/http_dispatcher.h"
#include "tinyrpc/net/http/http_request.h"
#include "tinyrpc/net/tinypb/tinypb_rpc_dispatcher.h"
#include "tinyrpc/net/tinypb/tinypb_data.h"
#include "tinyrpc/comm/log.h"

namespace tinyrpc {

MultiDispatcher::MultiDispatcher() {
  m_http_dispatcher = std::make_shared<HttpDispacther>();
  m_tinypb_dispatcher = std::make_shared<TinyPbRpcDispacther>();
}

MultiDispatcher::~MultiDispatcher() {
}

void MultiDispatcher::dispatch(AbstractData* data, TcpConnection* conn) {
  if (!data) {
    ErrorLog << "MultiDispatcher: data is nullptr";
    return;
  }

  // Determine which dispatcher to use based on data type
  HttpRequest* http_req = dynamic_cast<HttpRequest*>(data);
  if (http_req) {
    DebugLog << "MultiDispatcher: dispatching to HTTP dispatcher";
    m_http_dispatcher->dispatch(data, conn);
    return;
  }

  TinyPbStruct* pb_req = dynamic_cast<TinyPbStruct*>(data);
  if (pb_req) {
    DebugLog << "MultiDispatcher: dispatching to TinyPB dispatcher";
    m_tinypb_dispatcher->dispatch(data, conn);
    return;
  }

  ErrorLog << "MultiDispatcher: unknown data type";
}

bool MultiDispatcher::registerService(std::shared_ptr<google::protobuf::Service> service) {
  if (!service) {
    ErrorLog << "MultiDispatcher: service is nullptr";
    return false;
  }
  
  m_tinypb_dispatcher->registerService(service);
  return true;
}

bool MultiDispatcher::registerHttpServlet(const std::string& url_path, HttpServlet::ptr servlet) {
  if (!servlet) {
    ErrorLog << "MultiDispatcher: servlet is nullptr";
    return false;
  }

  m_http_dispatcher->registerServlet(url_path, servlet);
  return true;
}

AbstractDispatcher::ptr MultiDispatcher::getHttpDispatcher() {
  return m_http_dispatcher;
}

AbstractDispatcher::ptr MultiDispatcher::getTinyPbDispatcher() {
  return m_tinypb_dispatcher;
}

}

