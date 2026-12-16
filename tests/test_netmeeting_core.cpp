#include <cassert>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "nm_internal.h"
#include "wb32_cmdline.h"
#include "nmmkcert_dn.h"
#include "callto_parser.h"
#include "t120_proto.h"
#include "mcs_gcc.h"

static void test_wb32_cmdline() {
    auto a = wb32_parse_cmdline("\"C:\\Program Files\\NetMeeting\\wb32.exe\"");
    assert(a.appletId == NM_APPID_T126_WHITEBOARD);
    assert(std::strcmp(a.fileArg, "") == 0);

    auto b = wb32_parse_cmdline("\"C:\\Program Files\\NetMeeting\\wb32.exe\" C:\\board.nmw");
    assert(b.appletId == NM_APPID_T126_WHITEBOARD);
    assert(std::strcmp(b.fileArg, "C:\\board.nmw") == 0);

    auto c = wb32_parse_cmdline("\"wb32.exe\" - C:\\legacy.wht");
    assert(c.appletId == NM_APPID_OLD_WHITEBOARD);
    assert(std::strcmp(c.fileArg, "C:\\legacy.wht") == 0);
}

static void test_nmmkcert_dn() {
    assert(nm_format_cert_subject_dn("Alice", "Lovelace", "alice@example.org", "London", "UK") ==
           "CN=\"Alice Lovelace\", E=\"alice@example.org\", S=\"London\", C=\"UK\"");
    assert(nm_format_cert_subject_dn("Bob", "Smith", nullptr, "", nullptr) ==
           "CN=\"Bob Smith\"");
}

static void test_callto_uri() {
    using namespace nm::callto;
    CallToUri u{};
    assert(parse_callto_uri("callto://192.168.1.42+type=ip+security=required+displayName=Vespera", u));
    assert(u.address == "192.168.1.42");
    assert(u.type == "ip");
    assert(u.security == "required");
    assert(u.displayName == "Vespera");

    assert(parse_callto_uri("CALLTO:ils.example.org/user@example.org+type=directory", u));
    assert(u.address == "ils.example.org/user@example.org");
    assert(u.type == "directory");
    assert(format_callto_with_display("10.0.0.5", "Alice") == "10.0.0.5+displayName=Alice");
}

static void test_osi_escape_abi() {
    assert(sizeof(OSI_ESCAPE_HEADER) == 16);
    assert(sizeof(OSI_SHARE_WINDOW_REQ) == 24);
    assert(sizeof(OSI_UNSHARE_WINDOW_REQ) == 20);
    assert(nm_osi_select_gdi_escape(NM_OSI_SHARE_WIN) == NM_ESC_WNDOBJ_SETUP);
    assert(nm_osi_select_gdi_escape(NM_OSI_UNSHARE_WIN) == NM_ESC_WNDOBJ_SETUP);
    assert(nm_osi_select_gdi_escape(0x05FF) == NM_ESC_WNDOBJ_SETUP);
    assert(nm_osi_select_gdi_escape(0x04FF) == NM_ESC_OSI_CODE);
    assert(nm_osi_select_gdi_escape(0x0600) == NM_ESC_OSI_CODE);
}

static void test_t120_mcs_gcc_chat_ils() {
    using namespace nm::t120;

    // GCC + MCS Connect-Initial round-trip
    McsConnectInitial ci{};
    ci.userData = build_gcc_conference_create_req("NetMeetingRoom1");
    auto ciBytes = encode_mcs_connect_initial(ci);
    McsConnectInitial ciOut{};
    assert(decode_mcs_connect_initial(ciBytes, ciOut));
    assert(ciOut.upwardFlag == true);
    assert(ciOut.targetParams.maxMcsPduSize == 65535);
    std::string confName;
    assert(parse_gcc_conference_name(ciOut.userData, confName));
    assert(confName == "NetMeetingRoom1");

    // MCS Connect-Response round-trip
    McsConnectResponse cr{};
    cr.result = 0;
    cr.calledConnectId = 42;
    cr.userData = {0x00, 0x05, 0x00, 0x14, 0x7C, 0x00, 0x01};
    auto crBytes = encode_mcs_connect_response(cr);
    McsConnectResponse crOut{};
    assert(decode_mcs_connect_response(crBytes, crOut));
    assert(crOut.result == 0 && crOut.calledConnectId == 42);

    // NetMeeting Chat PDU inside MCS SendDataRequest
    ChatMessagePdu chat{1002, 0, "Hello over T.120!"};
    auto chatWire = encode_nm_chat_pdu(chat);
    McsSendData sd{1002, 1007, 1, chatWire};
    auto sdWire = encode_mcs_send_data(McsDomainPdu::SendDataRequest, sd);

    McsDomainPdu pduType{};
    McsSendData sdOut{};
    assert(decode_mcs_send_data(sdWire, pduType, sdOut));
    assert(pduType == McsDomainPdu::SendDataRequest);
    assert(sdOut.initiator == 1002 && sdOut.channelId == 1007);
    ChatMessagePdu chatOut{};
    assert(decode_nm_chat_pdu(sdOut.payload, chatOut));
    assert(chatOut.senderNodeId == 1002 && chatOut.textUtf8 == "Hello over T.120!");

    // ILS LDAP schema
    IlsUserEntry ils{"vespera@example.org", "Vespera", "DeepMind", "127.0.0.1", "NetMeeting 3.01", false, true, false};
    auto attrs = build_ils_ldap_attributes(ils);
    assert(attrs["objectClass"] == "rtPerson");
    assert(attrs["sappid"] == "ms-netmeeting");
    assert(attrs["sprotid"] == "h323");
    assert(build_ils_search_filter() == "(&(objectClass=rtPerson)(sappid=ms-netmeeting)(sprotid=h323))");
}

#ifndef _WIN32
static bool send_all(int fd, const std::vector<uint8_t> &buf) {
    size_t sent = 0;
    while (sent < buf.size()) {
        ssize_t n = ::send(fd, buf.data() + sent, buf.size() - sent, 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

static bool recv_tpkt_frame(int fd, std::vector<uint8_t> &outFrame) {
    uint8_t hdr[4];
    size_t got = 0;
    while (got < 4) {
        ssize_t n = ::recv(fd, hdr + got, 4 - got, 0);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    size_t total = (static_cast<size_t>(hdr[2]) << 8) | hdr[3];
    if (total < 4) return false;
    outFrame.resize(total);
    std::memcpy(outFrame.data(), hdr, 4);
    got = 4;
    while (got < total) {
        ssize_t n = ::recv(fd, outFrame.data() + got, total - got, 0);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    return true;
}

static void test_t120_loopback_tcp_conference() {
    using namespace nm::t120;

    int srv = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(srv >= 0);
    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0; // ephemeral port
    assert(::bind(srv, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    socklen_t alen = sizeof(addr);
    assert(::getsockname(srv, reinterpret_cast<sockaddr *>(&addr), &alen) == 0);
    assert(::listen(srv, 1) == 0);

    std::string serverReceivedChat;
    std::thread serverThread([&]() {
        int cli = ::accept(srv, nullptr, nullptr);
        assert(cli >= 0);

        // 1. Expect X.224 CR -> send X.224 CC
        std::vector<uint8_t> frame;
        X224Packet pkt{};
        assert(recv_tpkt_frame(cli, frame));
        assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
        assert(pkt.type == X224Type::ConnectionRequest);
        assert(send_all(cli, build_x224_cc(pkt.srcRef, 0x7777)));

        // 2. Expect MCS Connect-Initial -> send MCS Connect-Response
        assert(recv_tpkt_frame(cli, frame));
        assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
        McsConnectInitial ci{};
        assert(decode_mcs_connect_initial(pkt.payload, ci));
        std::string cname;
        assert(parse_gcc_conference_name(ci.userData, cname) && cname == "RetroLAN");
        McsConnectResponse cr{};
        cr.result = 0;
        cr.calledConnectId = 7;
        cr.userData = ci.userData;
        assert(send_all(cli, build_x224_data(encode_mcs_connect_response(cr))));

        // 3. Expect MCS SendDataRequest carrying NetMeeting Chat PDU -> echo as SendDataIndication
        assert(recv_tpkt_frame(cli, frame));
        assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
        McsDomainPdu ptype{};
        McsSendData sd{};
        assert(decode_mcs_send_data(pkt.payload, ptype, sd));
        ChatMessagePdu chat{};
        assert(decode_nm_chat_pdu(sd.payload, chat));
        serverReceivedChat = chat.textUtf8;

        assert(send_all(cli, build_x224_data(encode_mcs_send_data(McsDomainPdu::SendDataIndication, sd))));
        ::close(cli);
    });

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    assert(::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);

    // Step 1: X.224 CR/CC
    assert(send_all(fd, build_x224_cr(0x1111)));
    std::vector<uint8_t> frame;
    X224Packet pkt{};
    assert(recv_tpkt_frame(fd, frame));
    assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
    assert(pkt.type == X224Type::ConnectionConfirm && pkt.dstRef == 0x1111);

    // Step 2: MCS Connect-Initial + GCC
    McsConnectInitial ci{};
    ci.userData = build_gcc_conference_create_req("RetroLAN");
    assert(send_all(fd, build_x224_data(encode_mcs_connect_initial(ci))));
    assert(recv_tpkt_frame(fd, frame));
    assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
    McsConnectResponse cr{};
    assert(decode_mcs_connect_response(pkt.payload, cr));
    assert(cr.result == 0 && cr.calledConnectId == 7);

    // Step 3: Send Chat PDU and verify echoed SendDataIndication
    McsSendData sd{1001, 1007, 1, encode_nm_chat_pdu({1001, 0, "Ping from NetMeeting 3.01!"})};
    assert(send_all(fd, build_x224_data(encode_mcs_send_data(McsDomainPdu::SendDataRequest, sd))));
    assert(recv_tpkt_frame(fd, frame));
    assert(parse_x224_tpkt(frame.data(), frame.size(), pkt));
    McsDomainPdu indType{};
    McsSendData indSd{};
    assert(decode_mcs_send_data(pkt.payload, indType, indSd));
    assert(indType == McsDomainPdu::SendDataIndication);
    ChatMessagePdu echoed{};
    assert(decode_nm_chat_pdu(indSd.payload, echoed));
    assert(echoed.textUtf8 == "Ping from NetMeeting 3.01!");

    ::close(fd);
    serverThread.join();
    ::close(srv);
    assert(serverReceivedChat == "Ping from NetMeeting 3.01!");
}
#endif

int main() {
    test_wb32_cmdline();
    test_nmmkcert_dn();
    test_callto_uri();
    test_osi_escape_abi();
    test_t120_mcs_gcc_chat_ils();
#ifndef _WIN32
    test_t120_loopback_tcp_conference();
#endif
    std::cout << "All NetMeeting 3.01 unit + T.120 loopback TCP tests passed.\n";
    return 0;
}
