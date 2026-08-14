#include "proto_helper.hpp"
#include <arpa/inet.h>
#include <cstring>

namespace proto {

call::Message createMessage(uint64_t id, call::MessageType type, uint64_t source, uint64_t target,
                            const std::string& payload) {
    call::Message msg;
    msg.set_message_id(id);
    msg.set_type(type);
    if (!payload.empty()) {
        msg.set_message(payload);
    }
    return msg;
}

std::string serializeMessage(const call::Message& msg) {
    std::string data;
    if (!msg.SerializeToString(&data)) {
        throw std::runtime_error("Protobuf serialization failed");
    }
    return data;
}

bool deserializeMessage(const std::string& data, call::Message& out) {
    return out.ParseFromString(data);
}

std::vector<uint8_t> encodeFrame(const call::Message& msg) {
    std::string payload = serializeMessage(msg);
    uint32_t len = static_cast<uint32_t>(payload.size());
    uint32_t net_len = htonl(len);   // big-endian for network

    std::vector<uint8_t> frame(4 + len);
    std::memcpy(frame.data(), &net_len, 4);
    std::memcpy(frame.data() + 4, payload.data(), len);
    return frame;
}

uint32_t decodeFrameHeader(const std::array<uint8_t, 4>& buf) {
    uint32_t net_len;
    std::memcpy(&net_len, buf.data(), 4);
    return ntohl(net_len);   // convert back from big-endian
}

std::string messageTypeToString(call::MessageType type)
{
    switch (type)
    {
    case call::MessageType::REGISTER:
        return "REGISTER";
    case call::MessageType::REGISTERED:
        return "REGISTERED";
    case call::MessageType::TALKING:
        return "TALKING";
    case call::MessageType::END:
        return "END";
    case call::MessageType::ENDED:
        return "ENDED";
    default:
        return "UNKNOWN";
    }
}

}
