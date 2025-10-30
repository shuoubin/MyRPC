#ifndef TINYRPC_NET_MULTI_DISPATCHER_H
#define TINYRPC_NET_MULTI_DISPATCHER_H

#include <memory>
#include <google/protobuf/service.h>
#include "tinyrpc/net/abstract_dispatcher.h"
#include "tinyrpc/net/abstract_data.h"
#include "tinyrpc/net/http/http_servlet.h"

namespace tinyrpc {

// Forward declarations
class TcpConnection;
class HttpDispacther;
class TinyPbRpcDispacther;

class MultiDispatcher : public AbstractDispatcher {
 public:
  MultiDispatcher();
  ~MultiDispatcher();

  void dispatch(AbstractData* data, TcpConnection* conn) override;

  // Register protobuf service for TinyPB
  bool registerService(std::shared_ptr<google::protobuf::Service> service);

  // Register HTTP servlet
  bool registerHttpServlet(const std::string& url_path, HttpServlet::ptr servlet);

  // Get specific dispatchers
  AbstractDispatcher::ptr getHttpDispatcher();
  AbstractDispatcher::ptr getTinyPbDispatcher();

 private:
  std::shared_ptr<HttpDispacther> m_http_dispatcher;
  std::shared_ptr<TinyPbRpcDispacther> m_tinypb_dispatcher;
};

}

#endif

