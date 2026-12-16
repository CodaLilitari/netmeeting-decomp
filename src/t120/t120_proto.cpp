#include "t120_proto.h"

namespace nm::t120 {

std::vector<uint8_t> encode_tpkt(const std::vector<uint8_t> &x224Body) {
    const size_t total = 4 + x224Body.size();
    if (total > 0xFFFF) {
        return {};
    }
    std::vector<uint8_t> out;
    out.reserve(total);
    out.push_back(kTpktVersion);
    out.push_back(0x00);
    out.push_back(static_cast<uint8_t>((total >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(total & 0xFF));
    out.insert(out.end(), x224Body.begin(), x224Body.end());
    return out;
}

bool decode_tpkt(const uint8_t *data, size_t len, std::vector<uint8_t> &outBody, size_t *outConsumed) {
    if (!data || len < 4) {
        return false;
    }
    if (data[0] != kTpktVersion || data[1] != 0x00) {
        return false;
    }
    const size_t total = (static_cast<size_t>(data[2]) << 8) | data[3];
    if (total < 4 || total > len) {
        return false;
    }
    outBody.assign(data + 4, data + total);
    if (outConsumed) {
        *outConsumed = total;
    }
    return true;
}

std::vector<uint8_t> build_x224_cr(uint16_t srcRef) {
    // Length Indicator (6), CR (0xE0), DST-REF (0x0000), SRC-REF, Class 0 (0x00)
    std::vector<uint8_t> body = {
        0x06,
        static_cast<uint8_t>(X224Type::ConnectionRequest),
        0x00, 0x00,
        static_cast<uint8_t>((srcRef >> 8) & 0xFF),
        static_cast<uint8_t>(srcRef & 0xFF),
        0x00,
    };
    return encode_tpkt(body);
}

std::vector<uint8_t> build_x224_cc(uint16_t dstRef, uint16_t srcRef) {
    std::vector<uint8_t> body = {
        0x06,
        static_cast<uint8_t>(X224Type::ConnectionConfirm),
        static_cast<uint8_t>((dstRef >> 8) & 0xFF),
        static_cast<uint8_t>(dstRef & 0xFF),
        static_cast<uint8_t>((srcRef >> 8) & 0xFF),
        static_cast<uint8_t>(srcRef & 0xFF),
        0x00,
    };
    return encode_tpkt(body);
}

std::vector<uint8_t> build_x224_data(const std::vector<uint8_t> &mcsPayload, bool eot) {
    // Length Indicator (2), DT (0xF0), TPDU-NR/EOT (0x80 if EOT else 0x00)
    std::vector<uint8_t> body;
    body.reserve(3 + mcsPayload.size());
    body.push_back(0x02);
    body.push_back(static_cast<uint8_t>(X224Type::Data));
    body.push_back(eot ? 0x80 : 0x00);
    body.insert(body.end(), mcsPayload.begin(), mcsPayload.end());
    return encode_tpkt(body);
}

bool parse_x224_tpkt(const uint8_t *data, size_t len, X224Packet &outPkt, size_t *outConsumed) {
    std::vector<uint8_t> body;
    if (!decode_tpkt(data, len, body, outConsumed)) {
        return false;
    }
    if (body.size() < 2) {
        return false;
    }
    const size_t li = body[0];
    if (1 + li > body.size()) {
        return false;
    }
    const uint8_t code = body[1] & 0xF0;
    outPkt = X224Packet{};
    switch (code) {
        case 0xE0:
            if (li < 6) return false;
            outPkt.type = X224Type::ConnectionRequest;
            outPkt.dstRef = static_cast<uint16_t>((body[2] << 8) | body[3]);
            outPkt.srcRef = static_cast<uint16_t>((body[4] << 8) | body[5]);
            outPkt.classOption = body[6];
            break;
        case 0xD0:
            if (li < 6) return false;
            outPkt.type = X224Type::ConnectionConfirm;
            outPkt.dstRef = static_cast<uint16_t>((body[2] << 8) | body[3]);
            outPkt.srcRef = static_cast<uint16_t>((body[4] << 8) | body[5]);
            outPkt.classOption = body[6];
            break;
        case 0xF0:
            if (li < 2) return false;
            outPkt.type = X224Type::Data;
            outPkt.eot = (body[2] & 0x80) != 0;
            break;
        case 0x80:
            outPkt.type = X224Type::DisconnectRequest;
            break;
        default:
            return false;
    }
    outPkt.payload.assign(body.begin() + 1 + li, body.end());
    return true;
}

} // namespace nm::t120
