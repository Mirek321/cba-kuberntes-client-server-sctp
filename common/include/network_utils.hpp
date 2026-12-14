#pragma once

#include <cstdint>
#include <vector>
#include <string>

namespace network_utils {

// Message framing: length-prefixed protocol
// Format: [4-byte big-endian length][message data]
// Length field includes only message data, not the 4-byte header

constexpr size_t MESSAGE_HEADER_SIZE = 4;

struct SendResult {
    bool success;
    size_t bytes_sent;
    const char* error_msg;
};

struct RecvResult {
    bool success;
    std::vector<uint8_t> data;
    const char* error_msg;
};

// Robust send with complete message guarantee
// Sends length-prefixed message over socket
// Returns: success, bytes sent (including header), error message
SendResult send_message(int socket, const void* data, size_t data_len);

// Robust recv with complete message guarantee
// Receives length-prefixed message from socket
// Returns: success, received data (without header), error message
RecvResult recv_message(int socket);

// Multi-homing support: bind socket to multiple addresses
// Adds additional addresses to existing SCTP socket binding
// Useful for SCTP multi-homing (primary + secondary addresses)
// Returns: true on success, false on failure
bool bind_additional_addresses(int socket, const std::vector<std::string>& addresses, uint16_t port);

// Set SCTP socket options for multi-homing
// Enables automatic failover between addresses
// Returns: true on success, false on failure
bool configure_sctp_multihoming(int socket);

}  // namespace network_utils
