#include "sctp_utils.hpp"

#include <chrono>
#include <charconv>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>

#include <arpa/inet.h>
#include <netinet/sctp.h>
#include <sys/socket.h>

namespace sctp_utils {

std::optional<std::vector<sockaddr_in>> parse_addresses(const std::string& csv, uint16_t port)
{
    std::vector<sockaddr_in> result;
    std::stringstream stream(csv);
    std::string item;

    while (std::getline(stream, item, ','))
    {
        if (item.empty())
        {
            continue;
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        if (inet_pton(AF_INET, item.c_str(), &address.sin_addr) != 1)
        {
            std::cerr << "Invalid IPv4 address: " << item << '\n';
            return std::nullopt;
        }

        result.push_back(address);
    }

    return result;
}

std::optional<uint16_t> parse_u16(const std::string& text, const char* what)
{
    uint16_t port{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), port);

    if (error != std::errc{} || end != text.data() + text.size() || port == 0)
    {
        std::cerr << "Invalid " << what << ": " << text << '\n';
        return std::nullopt;
    }

    return port;
}

std::string env_or(const char* name, const std::string& fallback)
{
    const char* value = std::getenv(name);
    return value != nullptr ? value : fallback;
}

bool bind_all(int socket, std::vector<sockaddr_in>& addresses, uint16_t port)
{
    if (addresses.empty())
    {
        sockaddr_in any{};
        any.sin_family = AF_INET;
        any.sin_port = htons(port);
        any.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(socket, reinterpret_cast<sockaddr*>(&any), sizeof(any)) < 0)
        {
            perror("bind");
            return false;
        }
        return true;
    }

    if (sctp_bindx(socket,
                   reinterpret_cast<sockaddr*>(addresses.data()),
                   static_cast<int>(addresses.size()),
                   SCTP_BINDX_ADD_ADDR) < 0)
    {
        perror("sctp_bindx");
        return false;
    }
    return true;
}

bool subscribe_events(int socket, bool verbose_events)
{
    sctp_event_subscribe events{};
    events.sctp_data_io_event = 1;

    if (verbose_events)
    {
        events.sctp_association_event = 1;
        events.sctp_address_event = 1;
        events.sctp_send_failure_event = 1;
        events.sctp_shutdown_event = 1;
    }

    if (setsockopt(socket, IPPROTO_SCTP, SCTP_EVENTS, &events, sizeof(events)) < 0)
    {
        perror("setsockopt(SCTP_EVENTS)");
        return false;
    }
    return true;
}

bool set_streams(int socket, uint16_t streams)
{
    sctp_initmsg init{};
    init.sinit_num_ostreams = streams;
    init.sinit_max_instreams = streams;

    if (setsockopt(socket, IPPROTO_SCTP, SCTP_INITMSG, &init, sizeof(init)) < 0)
    {
        perror("setsockopt(SCTP_INITMSG)");
        return false;
    }
    return true;
}

namespace {

std::string address_to_string(const sockaddr* address)
{
    char text[INET6_ADDRSTRLEN] = "?";

    if (address->sa_family == AF_INET)
    {
        inet_ntop(AF_INET, &reinterpret_cast<const sockaddr_in*>(address)->sin_addr, text, sizeof(text));
    }
    else if (address->sa_family == AF_INET6)
    {
        inet_ntop(AF_INET6, &reinterpret_cast<const sockaddr_in6*>(address)->sin6_addr, text, sizeof(text));
    }
    return text;
}

std::string format_list(sockaddr* addresses, int count)
{
    std::string result;
    auto* cursor = reinterpret_cast<char*>(addresses);

    for (int i = 0; i < count; ++i)
    {
        auto* address = reinterpret_cast<sockaddr*>(cursor);
        if (!result.empty())
        {
            result += ", ";
        }
        result += address_to_string(address);
        cursor += address->sa_family == AF_INET6 ? sizeof(sockaddr_in6) : sizeof(sockaddr_in);
    }
    return result;
}

const char* assoc_state(uint16_t state)
{
    switch (state)
    {
    case SCTP_COMM_UP: return "COMM_UP";
    case SCTP_COMM_LOST: return "COMM_LOST";
    case SCTP_RESTART: return "RESTART";
    case SCTP_SHUTDOWN_COMP: return "SHUTDOWN_COMP";
    case SCTP_CANT_STR_ASSOC: return "CANT_STR_ASSOC";
    default: return "UNKNOWN";
    }
}

const char* path_state(int state)
{
    switch (state)
    {
    case SCTP_ADDR_AVAILABLE: return "ADDR_AVAILABLE";
    case SCTP_ADDR_UNREACHABLE: return "ADDR_UNREACHABLE";
    case SCTP_ADDR_REMOVED: return "ADDR_REMOVED";
    case SCTP_ADDR_ADDED: return "ADDR_ADDED";
    case SCTP_ADDR_MADE_PRIM: return "ADDR_MADE_PRIM";
    case SCTP_ADDR_CONFIRMED: return "ADDR_CONFIRMED";
    default: return "UNKNOWN";
    }
}

}  // namespace

std::string local_addresses(int socket)
{
    sockaddr* addresses = nullptr;
    const int count = sctp_getladdrs(socket, 0, &addresses);
    if (count <= 0)
    {
        return "(none)";
    }
    std::string result = format_list(addresses, count);
    sctp_freeladdrs(addresses);
    return result;
}

std::string peer_addresses(int socket)
{
    sockaddr* addresses = nullptr;
    const int count = sctp_getpaddrs(socket, 0, &addresses);
    if (count <= 0)
    {
        return "(none)";
    }
    std::string result = format_list(addresses, count);
    sctp_freepaddrs(addresses);
    return result;
}

std::string timestamp()
{
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;
    const std::time_t seconds = system_clock::to_time_t(now);

    std::tm local{};
    localtime_r(&seconds, &local);

    char text[32];
    std::snprintf(text, sizeof(text), "%02d:%02d:%02d.%03lld ",
                  local.tm_hour, local.tm_min, local.tm_sec, static_cast<long long>(ms));
    return text;
}

void print_notification(const char* prefix, const void* data, size_t length)
{
    const auto* notification = static_cast<const sctp_notification*>(data);
    if (length < sizeof(notification->sn_header))
    {
        return;
    }

    std::cout << timestamp() << prefix << "[event] ";

    switch (notification->sn_header.sn_type)
    {
    case SCTP_ASSOC_CHANGE:
    {
        const auto& change = notification->sn_assoc_change;
        std::cout << "ASSOC_CHANGE " << assoc_state(change.sac_state)
                  << " out-streams=" << change.sac_outbound_streams
                  << " in-streams=" << change.sac_inbound_streams;
        break;
    }
    case SCTP_PEER_ADDR_CHANGE:
    {
        const auto& change = notification->sn_paddr_change;
        std::cout << "PEER_ADDR_CHANGE "
                  << address_to_string(reinterpret_cast<const sockaddr*>(&change.spc_aaddr))
                  << " " << path_state(change.spc_state);
        break;
    }
    case SCTP_SHUTDOWN_EVENT:
        std::cout << "SHUTDOWN_EVENT (peer started shutdown)";
        break;
    case SCTP_SEND_FAILED:
        std::cout << "SEND_FAILED error=" << notification->sn_send_failed.ssf_error;
        break;
    default:
        std::cout << "type=" << notification->sn_header.sn_type;
        break;
    }

    std::cout << '\n';
}

}  // namespace sctp_utils
