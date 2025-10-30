#include "tinyrpc/net/protocol_sniffer.h"
#include "tinyrpc/net/http/http_codec.h"
#include "tinyrpc/net/tinypb/tinypb_codec.h"
#include "tinyrpc/comm/log.h"
#include <cstring>

namespace tinyrpc {

// TinyPB protocol magic numbers
static const char PB_START = 0x02;
static const char PB_END = 0x03;

ProtocolSniffer::ProtocolSniffer() 
    : m_protocol_detected(false) {
  m_http_codec = std::make_shared<HttpCodeC>();
  m_tinypb_codec = std::make_shared<TinyPbCodeC>();
  m_actual_codec = nullptr;
}

ProtocolSniffer::~ProtocolSniffer() {
}

ProtocalType ProtocolSniffer::detectProtocol(TcpBuffer* buf) {
  if (!buf || buf->readAble() < 1) {
    return Sniff_Protocal;  // Not enough data to detect
  }

  // Peek at the first byte without consuming it
  std::string buffer_str = buf->getBufferString();
  if (buffer_str.empty()) {
    return Sniff_Protocal;
  }

  char first_byte = buffer_str[0];

  // Check if it's TinyPB protocol (starts with 0x02)
  if (first_byte == PB_START) {
    DebugLog << "Detected TinyPB protocol";
    return TinyPb_Protocal;
  }

  // Check if it's HTTP protocol (starts with HTTP method)
  // HTTP methods: GET, POST, PUT, DELETE, HEAD, OPTIONS, PATCH, etc.
  if (buffer_str.length() >= 3) {
    std::string prefix = buffer_str.substr(0, 4);
    if (prefix == "GET " || prefix == "POST" || prefix == "PUT " || prefix == "HEAD" || 
        prefix == "DELE" || prefix == "OPTI" || prefix == "PATC" || prefix == "TRAC" || prefix == "CONN") {
      DebugLog << "Detected HTTP protocol";
      return Http_Protocal;
    }
  }

  // If we have enough data but can't identify, default to HTTP
  // This is a safe default as HTTP parsers usually fail gracefully
  if (buffer_str.length() >= 10) {
    InfoLog << "Unable to detect protocol clearly, defaulting to HTTP";
    return Http_Protocal;
  }

  // Need more data
  return Sniff_Protocal;
}

void ProtocolSniffer::encode(TcpBuffer* buf, AbstractData* data) {
  if (!m_actual_codec) {
    ErrorLog << "Protocol not detected yet, cannot encode";
    data->encode_succ = false;
    return;
  }
  
  m_actual_codec->encode(buf, data);
}

void ProtocolSniffer::decode(TcpBuffer* buf, AbstractData* data) {
  if (!buf || !data) {
    ErrorLog << "decode error! buf or data nullptr";
    return;
  }

  // If protocol not detected yet, try to detect it
  if (!m_protocol_detected) {
    ProtocalType detected_type = detectProtocol(buf);
    
    if (detected_type == Sniff_Protocal) {
      // Need more data to detect protocol
      DebugLog << "Need more data to detect protocol";
      data->decode_succ = false;
      return;
    }

    // Set the actual codec based on detected protocol
    setActualCodec(detected_type);
  }

  // Use the detected codec to decode
  if (m_actual_codec) {
    m_actual_codec->decode(buf, data);
  } else {
    ErrorLog << "No codec available for decoding";
    data->decode_succ = false;
  }
}

ProtocalType ProtocolSniffer::getProtocalType() {
  if (m_actual_codec) {
    return m_actual_codec->getProtocalType();
  }
  return Sniff_Protocal;
}

AbstractCodeC::ptr ProtocolSniffer::getActualCodec() {
  return m_actual_codec;
}

void ProtocolSniffer::setActualCodec(ProtocalType type) {
  if (type == Http_Protocal) {
    m_actual_codec = m_http_codec;
    m_protocol_detected = true;
    InfoLog << "Protocol sniffing: HTTP protocol detected and codec set";
  } else if (type == TinyPb_Protocal) {
    m_actual_codec = m_tinypb_codec;
    m_protocol_detected = true;
    InfoLog << "Protocol sniffing: TinyPB protocol detected and codec set";
  } else {
    ErrorLog << "Unknown protocol type: " << type;
  }
}

}

