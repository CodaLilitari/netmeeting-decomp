#include "mcs_gcc.h"

#include <cstring>

namespace nm::t120 {

namespace {

void ber_push_len(std::vector<uint8_t> &out, size_t len) {
    if (len < 0x80) {
        out.push_back(static_cast<uint8_t>(len));
    } else if (len <= 0xFF) {
        out.push_back(0x81);
        out.push_back(static_cast<uint8_t>(len));
    } else {
        out.push_back(0x82);
        out.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
        out.push_back(static_cast<uint8_t>(len & 0xFF));
    }
}

bool ber_read_len(const std::vector<uint8_t> &buf, size_t &pos, size_t &outLen) {
    if (pos >= buf.size()) return false;
    uint8_t b = buf[pos++];
    if ((b & 0x80) == 0) {
        outLen = b;
        return pos + outLen <= buf.size();
    }
    size_t n = b & 0x7F;
    if (n == 0 || n > 4 || pos + n > buf.size()) return false;
    size_t val = 0;
    for (size_t i = 0; i < n; ++i) {
        val = (val << 8) | buf[pos++];
    }
    outLen = val;
    return pos + outLen <= buf.size();
}

void ber_push_uint(std::vector<uint8_t> &out, uint8_t tag, uint32_t val) {
    std::vector<uint8_t> bytes;
    if (val == 0) {
        bytes.push_back(0);
    } else {
        uint32_t v = val;
        while (v > 0) {
            bytes.insert(bytes.begin(), static_cast<uint8_t>(v & 0xFF));
            v >>= 8;
        }
        if (bytes[0] & 0x80) {
            bytes.insert(bytes.begin(), 0x00); // keep non-negative in BER signed INTEGER
        }
    }
    out.push_back(tag);
    ber_push_len(out, bytes.size());
    out.insert(out.end(), bytes.begin(), bytes.end());
}

bool ber_read_uint(const std::vector<uint8_t> &buf, size_t &pos, uint8_t expectedTag, uint32_t &outVal) {
    if (pos >= buf.size() || buf[pos] != expectedTag) return false;
    ++pos;
    size_t len = 0;
    if (!ber_read_len(buf, pos, len) || len == 0 || len > 5) return false;
    uint32_t v = 0;
    for (size_t i = 0; i < len; ++i) {
        v = (v << 8) | buf[pos++];
    }
    outVal = v;
    return true;
}

void ber_push_octets(std::vector<uint8_t> &out, const std::vector<uint8_t> &octets) {
    out.push_back(0x04);
    ber_push_len(out, octets.size());
    out.insert(out.end(), octets.begin(), octets.end());
}

bool ber_read_octets(const std::vector<uint8_t> &buf, size_t &pos, std::vector<uint8_t> &out) {
    if (pos >= buf.size() || buf[pos] != 0x04) return false;
    ++pos;
    size_t len = 0;
    if (!ber_read_len(buf, pos, len)) return false;
    out.assign(buf.begin() + pos, buf.begin() + pos + len);
    pos += len;
    return true;
}

void ber_push_domain_params(std::vector<uint8_t> &out, const McsDomainParams &p) {
    std::vector<uint8_t> seq;
    ber_push_uint(seq, 0x02, p.maxChannelIds);
    ber_push_uint(seq, 0x02, p.maxUserIds);
    ber_push_uint(seq, 0x02, p.maxTokenIds);
    ber_push_uint(seq, 0x02, p.numPriorities);
    ber_push_uint(seq, 0x02, p.minThroughput);
    ber_push_uint(seq, 0x02, p.maxHeight);
    ber_push_uint(seq, 0x02, p.maxMcsPduSize);
    ber_push_uint(seq, 0x02, p.protocolVersion);
    out.push_back(0x30); // SEQUENCE
    ber_push_len(out, seq.size());
    out.insert(out.end(), seq.begin(), seq.end());
}

bool ber_read_domain_params(const std::vector<uint8_t> &buf, size_t &pos, McsDomainParams &p) {
    if (pos >= buf.size() || buf[pos] != 0x30) return false;
    ++pos;
    size_t seqLen = 0;
    if (!ber_read_len(buf, pos, seqLen)) return false;
    const size_t endPos = pos + seqLen;
    if (!ber_read_uint(buf, pos, 0x02, p.maxChannelIds)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.maxUserIds)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.maxTokenIds)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.numPriorities)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.minThroughput)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.maxHeight)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.maxMcsPduSize)) return false;
    if (!ber_read_uint(buf, pos, 0x02, p.protocolVersion)) return false;
    pos = endPos;
    return true;
}

// ITU T.124 GCC Object Key: {0 0 20 124 0 1}
static constexpr uint8_t kGccObjectKey[5] = {0x00, 0x14, 0x7C, 0x00, 0x01};

} // namespace

std::vector<uint8_t> encode_mcs_connect_initial(const McsConnectInitial &ci) {
    std::vector<uint8_t> body;
    ber_push_octets(body, ci.callingDomainSelector);
    ber_push_octets(body, ci.calledDomainSelector);
    body.push_back(0x01); // BOOLEAN
    body.push_back(0x01);
    body.push_back(ci.upwardFlag ? 0xFF : 0x00);
    ber_push_domain_params(body, ci.targetParams);
    ber_push_domain_params(body, ci.minParams);
    ber_push_domain_params(body, ci.maxParams);
    ber_push_octets(body, ci.userData);

    std::vector<uint8_t> out;
    out.push_back(0x7F);
    out.push_back(kMcsTagConnectInitial);
    ber_push_len(out, body.size());
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

bool decode_mcs_connect_initial(const std::vector<uint8_t> &buf, McsConnectInitial &out) {
    if (buf.size() < 4 || buf[0] != 0x7F || buf[1] != kMcsTagConnectInitial) return false;
    size_t pos = 2;
    size_t len = 0;
    if (!ber_read_len(buf, pos, len)) return false;
    out = McsConnectInitial{};
    if (!ber_read_octets(buf, pos, out.callingDomainSelector)) return false;
    if (!ber_read_octets(buf, pos, out.calledDomainSelector)) return false;
    if (pos + 3 > buf.size() || buf[pos] != 0x01 || buf[pos + 1] != 0x01) return false;
    out.upwardFlag = (buf[pos + 2] != 0);
    pos += 3;
    if (!ber_read_domain_params(buf, pos, out.targetParams)) return false;
    if (!ber_read_domain_params(buf, pos, out.minParams)) return false;
    if (!ber_read_domain_params(buf, pos, out.maxParams)) return false;
    if (!ber_read_octets(buf, pos, out.userData)) return false;
    return true;
}

std::vector<uint8_t> encode_mcs_connect_response(const McsConnectResponse &cr) {
    std::vector<uint8_t> body;
    ber_push_uint(body, 0x0A, cr.result); // ENUMERATED
    ber_push_uint(body, 0x02, cr.calledConnectId);
    ber_push_domain_params(body, cr.domainParams);
    ber_push_octets(body, cr.userData);

    std::vector<uint8_t> out;
    out.push_back(0x7F);
    out.push_back(kMcsTagConnectResponse);
    ber_push_len(out, body.size());
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

bool decode_mcs_connect_response(const std::vector<uint8_t> &buf, McsConnectResponse &out) {
    if (buf.size() < 4 || buf[0] != 0x7F || buf[1] != kMcsTagConnectResponse) return false;
    size_t pos = 2;
    size_t len = 0;
    if (!ber_read_len(buf, pos, len)) return false;
    out = McsConnectResponse{};
    uint32_t res = 0;
    if (!ber_read_uint(buf, pos, 0x0A, res)) return false;
    out.result = static_cast<uint8_t>(res);
    if (!ber_read_uint(buf, pos, 0x02, out.calledConnectId)) return false;
    if (!ber_read_domain_params(buf, pos, out.domainParams)) return false;
    if (!ber_read_octets(buf, pos, out.userData)) return false;
    return true;
}

std::vector<uint8_t> build_gcc_conference_create_req(const std::string &conferenceName) {
    // T.124 ConnectData envelope: Key(t124 {0.0.20.124.0.1}) + ConferenceCreateRequest + name
    std::vector<uint8_t> out = {0x00, 0x05}; // object key len = 5
    out.insert(out.end(), std::begin(kGccObjectKey), std::end(kGccObjectKey));
    const uint8_t nameLen = static_cast<uint8_t>(conferenceName.size() > 255 ? 255 : conferenceName.size());
    out.push_back(0x00); // ConferenceCreateRequest choice
    out.push_back(nameLen);
    out.insert(out.end(), conferenceName.begin(), conferenceName.begin() + nameLen);
    return out;
}

bool parse_gcc_conference_name(const std::vector<uint8_t> &gccUserData, std::string &outName) {
    if (gccUserData.size() < 9 || gccUserData[0] != 0x00 || gccUserData[1] != 0x05) {
        return false;
    }
    if (std::memcmp(gccUserData.data() + 2, kGccObjectKey, 5) != 0) {
        return false;
    }
    const size_t nameLen = gccUserData[8];
    if (9 + nameLen > gccUserData.size()) {
        return false;
    }
    outName.assign(reinterpret_cast<const char *>(gccUserData.data() + 9), nameLen);
    return true;
}

std::vector<uint8_t> encode_mcs_send_data(McsDomainPdu type, const McsSendData &sd) {
    // T.125 PER SendDataRequest (0x64) / SendDataIndication (0x68):
    //   [opcode:1][initiator-1001:2][channelId:2][priority+seg:1][len:1..2][payload]
    std::vector<uint8_t> out;
    out.reserve(8 + sd.payload.size());
    out.push_back(static_cast<uint8_t>(type));
    const uint16_t initOff = (sd.initiator >= 1001) ? static_cast<uint16_t>(sd.initiator - 1001) : 0;
    out.push_back(static_cast<uint8_t>((initOff >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(initOff & 0xFF));
    out.push_back(static_cast<uint8_t>((sd.channelId >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(sd.channelId & 0xFF));
    // priority (2 bits at bit 6..7) | segmentation begin+end (0x30)
    out.push_back(static_cast<uint8_t>(((sd.priority & 0x03) << 6) | 0x30));
    if (sd.payload.size() < 0x80) {
        out.push_back(static_cast<uint8_t>(sd.payload.size()));
    } else {
        const uint16_t sz = static_cast<uint16_t>(sd.payload.size() & 0x3FFF);
        out.push_back(static_cast<uint8_t>(0x80 | ((sz >> 8) & 0x3F)));
        out.push_back(static_cast<uint8_t>(sz & 0xFF));
    }
    out.insert(out.end(), sd.payload.begin(), sd.payload.end());
    return out;
}

bool decode_mcs_send_data(const std::vector<uint8_t> &buf, McsDomainPdu &outType, McsSendData &outSd) {
    if (buf.size() < 7) return false;
    const uint8_t op = buf[0] & 0xFC;
    if (op != static_cast<uint8_t>(McsDomainPdu::SendDataRequest) &&
        op != static_cast<uint8_t>(McsDomainPdu::SendDataIndication)) {
        return false;
    }
    outType = static_cast<McsDomainPdu>(op);
    outSd = McsSendData{};
    const uint16_t initOff = static_cast<uint16_t>((buf[1] << 8) | buf[2]);
    outSd.initiator = static_cast<uint16_t>(initOff + 1001);
    outSd.channelId = static_cast<uint16_t>((buf[3] << 8) | buf[4]);
    outSd.priority  = static_cast<uint8_t>((buf[5] >> 6) & 0x03);
    size_t pos = 6;
    size_t plen = 0;
    if ((buf[pos] & 0x80) == 0) {
        plen = buf[pos++];
    } else {
        if (pos + 2 > buf.size()) return false;
        plen = ((static_cast<size_t>(buf[pos] & 0x3F)) << 8) | buf[pos + 1];
        pos += 2;
    }
    if (pos + plen > buf.size()) return false;
    outSd.payload.assign(buf.begin() + pos, buf.begin() + pos + plen);
    return true;
}

std::vector<uint8_t> encode_nm_chat_pdu(const ChatMessagePdu &msg) {
    // 8-byte header (senderNodeId LE, flags LE) + UTF-16LE null-terminated text
    std::vector<uint8_t> out;
    out.reserve(8 + (msg.textUtf8.size() + 1) * 2);
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>((msg.senderNodeId >> (8 * i)) & 0xFF));
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>((msg.flags >> (8 * i)) & 0xFF));
    for (unsigned char ch : msg.textUtf8) {
        out.push_back(ch);
        out.push_back(0x00);
    }
    out.push_back(0x00);
    out.push_back(0x00);
    return out;
}

bool decode_nm_chat_pdu(const std::vector<uint8_t> &buf, ChatMessagePdu &out) {
    if (buf.size() < 10 || ((buf.size() - 8) % 2) != 0) return false;
    out = ChatMessagePdu{};
    out.senderNodeId = static_cast<uint32_t>(buf[0]) |
                       (static_cast<uint32_t>(buf[1]) << 8) |
                       (static_cast<uint32_t>(buf[2]) << 16) |
                       (static_cast<uint32_t>(buf[3]) << 24);
    out.flags = static_cast<uint32_t>(buf[4]) |
                (static_cast<uint32_t>(buf[5]) << 8) |
                (static_cast<uint32_t>(buf[6]) << 16) |
                (static_cast<uint32_t>(buf[7]) << 24);
    out.textUtf8.clear();
    for (size_t i = 8; i + 1 < buf.size(); i += 2) {
        uint16_t wc = static_cast<uint16_t>(buf[i] | (buf[i + 1] << 8));
        if (wc == 0) break;
        out.textUtf8.push_back(static_cast<char>(wc & 0x7F));
    }
    return true;
}

std::map<std::string, std::string> build_ils_ldap_attributes(const IlsUserEntry &user) {
    return {
        {"objectClass", "rtPerson"},
        {"cn", user.email},
        {"rfc822Mailbox", user.email},
        {"givenName", user.firstName},
        {"surname", user.lastName},
        {"ipAddress", user.ipAddress},
        {"comment", user.comment},
        {"sappid", "ms-netmeeting"},
        {"sprotid", "h323"},
        {"sprotmimetype", "text/h323"},
        {"smimetype", "text/iuls"},
        {"ilsa32833566", user.inCall ? "1" : "0"},
        {"ilsa26214430", user.hasAudio ? "1" : "0"},
        {"ilsa26279966", user.hasVideo ? "1" : "0"},
    };
}

std::string build_ils_search_filter(const std::string &appId, const std::string &protId) {
    return "(&(objectClass=rtPerson)(sappid=" + appId + ")(sprotid=" + protId + "))";
}

} // namespace nm::t120
