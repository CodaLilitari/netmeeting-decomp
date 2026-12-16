#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace nm::t120 {

// ---------------------------------------------------------------------------
// ITU T.125 MCS (Multipoint Communication Service) + T.124 GCC Conference
// + NetMeeting Chat (nmchat.dll) PDU + ILS LDAP Directory Schema
// ---------------------------------------------------------------------------

// BER application tags for MCS Connect-Initial (101) and Connect-Response (102)
static constexpr uint8_t kMcsTagConnectInitial  = 0x65; // 0x7F 0x65
static constexpr uint8_t kMcsTagConnectResponse = 0x66; // 0x7F 0x66

// T.125 DomainMCSPDU PER opcodes (top 6 bits of first byte)
enum class McsDomainPdu : uint8_t {
    ErectDomainRequest   = 0x04,
    AttachUserRequest    = 0x28,
    AttachUserConfirm    = 0x2C,
    ChannelJoinRequest   = 0x38,
    ChannelJoinConfirm   = 0x3C,
    SendDataRequest      = 0x64,
    SendDataIndication   = 0x68,
};

struct McsDomainParams {
    uint32_t maxChannelIds   = 34;
    uint32_t maxUserIds      = 2;
    uint32_t maxTokenIds     = 0;
    uint32_t numPriorities   = 1;
    uint32_t minThroughput   = 0;
    uint32_t maxHeight       = 1;
    uint32_t maxMcsPduSize   = 65535;
    uint32_t protocolVersion = 2;
};

struct McsConnectInitial {
    std::vector<uint8_t> callingDomainSelector = {0x01};
    std::vector<uint8_t> calledDomainSelector  = {0x01};
    bool upwardFlag = true;
    McsDomainParams targetParams{};
    McsDomainParams minParams{1, 1, 1, 1, 0, 1, 1056, 2};
    McsDomainParams maxParams{65535, 64535, 65535, 1, 0, 1, 65535, 2};
    std::vector<uint8_t> userData; // T.124 GCC ConferenceCreateRequest
};

struct McsConnectResponse {
    uint8_t result = 0; // rt-successful (0)
    uint32_t calledConnectId = 0;
    McsDomainParams domainParams{};
    std::vector<uint8_t> userData; // T.124 GCC ConferenceCreateResponse
};

struct McsSendData {
    uint16_t initiator = 0;
    uint16_t channelId = 0;
    uint8_t  priority  = 1; // high=0, medium=1, low=2
    std::vector<uint8_t> payload;
};

// NetMeeting T.120 Chat PDU (carried inside MCS SendData on the chat channel)
struct ChatMessagePdu {
    uint32_t senderNodeId = 0;
    uint32_t flags = 0;
    std::string textUtf8;
};

// NetMeeting ILS (Internet Locator Service, port 1002/389) LDAP user record
struct IlsUserEntry {
    std::string email;       // cn / rfc822Mailbox
    std::string firstName;   // givenName
    std::string lastName;    // surname
    std::string ipAddress;   // ipAddress (decimal or dotted-quad)
    std::string comment;     // comment
    bool inCall = false;     // ilsa32833566 = 1/0
    bool hasAudio = true;    // ilsa26214430 = 1/0
    bool hasVideo = false;   // ilsa26279966 = 1/0
};

// BER helpers + MCS Connect-Initial / Connect-Response codecs
std::vector<uint8_t> encode_mcs_connect_initial(const McsConnectInitial &ci);
bool decode_mcs_connect_initial(const std::vector<uint8_t> &buf, McsConnectInitial &out);

std::vector<uint8_t> encode_mcs_connect_response(const McsConnectResponse &cr);
bool decode_mcs_connect_response(const std::vector<uint8_t> &buf, McsConnectResponse &out);

// Minimal T.124 GCC ConferenceCreateRequest / ConferenceCreateResponse userData envelopes
std::vector<uint8_t> build_gcc_conference_create_req(const std::string &conferenceName);
bool parse_gcc_conference_name(const std::vector<uint8_t> &gccUserData, std::string &outName);

// MCS Domain PDUs (SendDataRequest / SendDataIndication)
std::vector<uint8_t> encode_mcs_send_data(McsDomainPdu type, const McsSendData &sd);
bool decode_mcs_send_data(const std::vector<uint8_t> &buf, McsDomainPdu &outType, McsSendData &outSd);

// NetMeeting Chat PDU (UTF-16LE wire text)
std::vector<uint8_t> encode_nm_chat_pdu(const ChatMessagePdu &msg);
bool decode_nm_chat_pdu(const std::vector<uint8_t> &buf, ChatMessagePdu &out);

// NetMeeting ILS LDAP attribute map & search filter builder (compatible with VintageHive / Site Server ILS)
std::map<std::string, std::string> build_ils_ldap_attributes(const IlsUserEntry &user);
std::string build_ils_search_filter(const std::string &appId = "ms-netmeeting",
                                    const std::string &protId = "h323");

} // namespace nm::t120
