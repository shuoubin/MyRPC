#include "tinyrpc/net/tcp/heartbeat_manager.h"
#include "tinyrpc/net/tcp/tcp_connection.h"
#include "tinyrpc/net/reactor.h"
#include "tinyrpc/comm/log.h"
#include "tinyrpc/comm/msg_req.h"

namespace tinyrpc {

// ==================== ClientHeartbeatManager ====================

ClientHeartbeatManager::ClientHeartbeatManager(TcpConnection* conn, Reactor* reactor, const HeartbeatConfig& config)
  : m_connection(conn), m_reactor(reactor), m_config(config) {
  DebugLog << "ClientHeartbeatManager created with interval=" << m_config.heartbeat_interval_ms << "ms";
}

ClientHeartbeatManager::~ClientHeartbeatManager() {
  stop();
  DebugLog << "ClientHeartbeatManager destroyed";
}

void ClientHeartbeatManager::start() {
  if (!m_config.enable_heartbeat) {
    DebugLog << "Heartbeat is disabled, not starting";
    return;
  }

  if (m_started) {
    DebugLog << "Heartbeat already started";
    return;
  }

  m_started = true;

  // Create a repeating timer event
  auto timer_callback = [this]() {
    if (m_started && m_config.enable_heartbeat) {
      sendHeartbeat();
    }
  };

  m_timer_event = std::make_shared<TimerEvent>(
    m_config.heartbeat_interval_ms,
    true,  // repeated
    timer_callback
  );

  m_reactor->getTimer()->addTimerEvent(m_timer_event);
  
  InfoLog << "ClientHeartbeatManager started, will send heartbeat every " 
          << m_config.heartbeat_interval_ms << "ms";
}

void ClientHeartbeatManager::stop() {
  if (!m_started) {
    return;
  }

  m_started = false;

  if (m_timer_event) {
    m_timer_event->cancle();
    m_timer_event.reset();
  }

  InfoLog << "ClientHeartbeatManager stopped";
}

void ClientHeartbeatManager::setConfig(const HeartbeatConfig& config) {
  bool was_started = m_started;
  
  if (was_started) {
    stop();
  }

  m_config = config;

  if (was_started && m_config.enable_heartbeat) {
    start();
  }
}

void ClientHeartbeatManager::sendHeartbeat() {
  if (!m_connection) {
    ErrorLog << "Connection is null, cannot send heartbeat";
    return;
  }

  TcpConnectionState state = m_connection->getState();
  if (state != Connected) {
    DebugLog << "Connection not in Connected state, skip sending heartbeat";
    return;
  }

  TinyPbStruct::pb_ptr heartbeat = createHeartbeatRequest();
  
  // Encode and send
  AbstractCodeC::ptr codec = m_connection->getCodec();
  if (!codec) {
    ErrorLog << "Codec is null, cannot send heartbeat";
    return;
  }

  TcpBuffer* out_buffer = m_connection->getOutBuffer();
  codec->encode(out_buffer, heartbeat.get());

  if (heartbeat->encode_succ) {
    DebugLog << "Heartbeat request sent, msg_req=" << heartbeat->msg_req;
  } else {
    ErrorLog << "Failed to encode heartbeat request";
  }
}

TinyPbStruct::pb_ptr ClientHeartbeatManager::createHeartbeatRequest() {
  TinyPbStruct::pb_ptr heartbeat = std::make_shared<TinyPbStruct>();
  heartbeat->msg_req = MsgReqUtil::genMsgNumber();
  heartbeat->msg_req_len = heartbeat->msg_req.length();
  heartbeat->service_full_name = "HEARTBEAT";
  heartbeat->service_name_len = heartbeat->service_full_name.length();
  heartbeat->msg_type = MSG_TYPE_HEARTBEAT_REQUEST;
  heartbeat->err_code = 0;
  heartbeat->err_info = "";
  heartbeat->err_info_len = 0;
  heartbeat->pb_data = "";
  
  return heartbeat;
}

// ==================== ServerHeartbeatManager ====================

ServerHeartbeatManager::ServerHeartbeatManager(TcpConnection* conn)
  : m_connection(conn) {
  DebugLog << "ServerHeartbeatManager created";
}

ServerHeartbeatManager::~ServerHeartbeatManager() {
  DebugLog << "ServerHeartbeatManager destroyed";
}

bool ServerHeartbeatManager::handleHeartbeat(TinyPbStruct* data) {
  if (!data) {
    return false;
  }

  // Check if this is a heartbeat request
  if (data->msg_type != MSG_TYPE_HEARTBEAT_REQUEST) {
    return false;  // Not a heartbeat message
  }

  DebugLog << "Received heartbeat request, msg_req=" << data->msg_req;

  // Create and send heartbeat response
  TinyPbStruct::pb_ptr response = createHeartbeatResponse(data->msg_req);
  
  AbstractCodeC::ptr codec = m_connection->getCodec();
  if (!codec) {
    ErrorLog << "Codec is null, cannot send heartbeat response";
    return true;  // Still a heartbeat message, just failed to respond
  }

  TcpBuffer* out_buffer = m_connection->getOutBuffer();
  codec->encode(out_buffer, response.get());

  if (response->encode_succ) {
    DebugLog << "Heartbeat response sent, msg_req=" << response->msg_req;
  } else {
    ErrorLog << "Failed to encode heartbeat response";
  }

  return true;  // This is a heartbeat message
}

TinyPbStruct::pb_ptr ServerHeartbeatManager::createHeartbeatResponse(const std::string& msg_req) {
  TinyPbStruct::pb_ptr response = std::make_shared<TinyPbStruct>();
  response->msg_req = msg_req;
  response->msg_req_len = msg_req.length();
  response->service_full_name = "HEARTBEAT";
  response->service_name_len = response->service_full_name.length();
  response->msg_type = MSG_TYPE_HEARTBEAT_RESPONSE;
  response->err_code = 0;
  response->err_info = "";
  response->err_info_len = 0;
  response->pb_data = "";
  
  return response;
}

}

