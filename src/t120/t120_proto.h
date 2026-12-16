#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nm::t120 {

// Standard NetMeeting / ITU T.120 TCP port (RFC 1006 TPKT + ISO 8073 X.224 Class 0)
static constexpr uint16_t kDefaultPort = 1503;

// RFC 1006 TPKT Header (4 bytes)
static constexpr uint8_t kTpktVersion = 0x03;

// ISO 8073 X.224 TPDU codes (high nibble in byte 1 of X.224 header)
enum class X224Type : uint8_t {
    ConnectionRequest = 0xE0, // CR
    ConnectionConfirm = 0xD0, // CC
    DisconnectRequest = 0x80, // DR
    Data              = 0xF0, // DT
    Error             = 0x70, // ER
};

struct X224Packet {
    X224Type type = X224Type::Data;
    uint16_t dstRef = 0;
    uint16_t srcRef = 0;
    uint8_t  classOption = 0;
    bool     eot = true; // End-Of-Transmission bit for DT packets
    std::vector<uint8_t> payload;
};

// Wrap an arbitrary X.224 TPDU payload inside an RFC 1006 TPKT frame.
std::vector<uint8_t> encode_tpkt(const std::vector<uint8_t> &x224Body);

// Extract the X.224 TPDU from a TPKT frame. Returns false if truncated or invalid.
bool decode_tpkt(const uint8_t *data, size_t len, std::vector<uint8_t> &outBody, size_t *outConsumed = nullptr);

// Build X.224 Connection Request (CR), Connection Confirm (CC), or Data (DT) framed in TPKT.
std::vector<uint8_t> build_x224_cr(uint16_t srcRef);
std::vector<uint8_t> build_x224_cc(uint16_t dstRef, uint16_t srcRef);
std::vector<uint8_t> build_x224_data(const std::vector<uint8_t> &mcsPayload, bool eot = true);

// Decode a complete TPKT+X.224 packet.
bool parse_x224_tpkt(const uint8_t *data, size_t len, X224Packet &outPkt, size_t *outConsumed = nullptr);

} // namespace nm::t120
