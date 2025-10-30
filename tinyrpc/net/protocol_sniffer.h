#ifndef TINYRPC_NET_PROTOCOL_SNIFFER_H
#define TINYRPC_NET_PROTOCOL_SNIFFER_H

#include <memory>
#include "tinyrpc/net/abstract_codec.h"
#include "tinyrpc/net/tcp/tcp_buffer.h"

namespace tinyrpc {

// Forward declarations
class HttpCodeC;
class TinyPbCodeC;

class ProtocolSniffer : public AbstractCodeC {
 public:
  ProtocolSniffer();
  ~ProtocolSniffer();

  // Detect protocol and delegate to the appropriate codec
  void encode(TcpBuffer* buf, AbstractData* data) override;
  void decode(TcpBuffer* buf, AbstractData* data) override;
  
  ProtocalType getProtocalType() override;

  // Detect protocol type from buffer
  static ProtocalType detectProtocol(TcpBuffer* buf);

  // Get the actual codec being used after detection
  AbstractCodeC::ptr getActualCodec();

  // Set the detected codec
  void setActualCodec(ProtocalType type);

 private:
  AbstractCodeC::ptr m_http_codec;
  AbstractCodeC::ptr m_tinypb_codec;
  AbstractCodeC::ptr m_actual_codec;  // The codec that is actually being used
  bool m_protocol_detected;
};

}

#endif

