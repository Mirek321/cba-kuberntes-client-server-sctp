#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <netinet/in.h>

// Small helpers shared by the SCTP server and client.
namespace sctp_utils {

// "192.168.100.101,192.168.200.101" -> list of IPv4 socket addresses
// with the given port. Returns std::nullopt if any address is invalid.
std::optional<std::vector<sockaddr_in>> parse_addresses(const std::string& csv, uint16_t port);

// Parse a number in 1-65535; `what` names it in the error message.
std::optional<uint16_t> parse_u16(const std::string& text, const char* what);

// Value of an environment variable, or the fallback when it is not set.
std::string env_or(const char* name, const std::string& fallback);

// Bind the socket to every address in the list (SCTP multihoming).
// An empty list binds to all local addresses (INADDR_ANY).
bool bind_all(int socket, std::vector<sockaddr_in>& addresses, uint16_t port);

// Subscribe to SCTP notifications. Data I/O events are always enabled
// so that received messages carry their stream number. When
// `verbose_events` is true, association, peer address, shutdown and
// send-failure notifications are enabled too.
bool subscribe_events(int socket, bool verbose_events);

// Ask for `streams` outbound / inbound streams on new associations.
bool set_streams(int socket, uint16_t streams);

// Human readable list of local or peer addresses of an association.
std::string local_addresses(int socket);
std::string peer_addresses(int socket);

// Wall-clock time "HH:MM:SS.mmm ", used to prefix log lines.
std::string timestamp();

// Print an SCTP notification (received with MSG_NOTIFICATION) to stdout.
void print_notification(const char* prefix, const void* data, size_t length);

}  // namespace sctp_utils
