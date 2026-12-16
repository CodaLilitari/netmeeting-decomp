#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>

#include "nm_internal.h"
#include "wb32_cmdline.h"
#include "t120_proto.h"

static void test_wb32_cmdline() {
    // 1. No file argument -> T.126 whiteboard (2), empty arg
    auto a = wb32_parse_cmdline("\"C:\\Program Files\\NetMeeting\\wb32.exe\"");
    assert(a.appletId == NM_APPID_T126_WHITEBOARD);
    assert(std::strcmp(a.fileArg, "") == 0);

    // 2. Quoted exe + .nmw file -> T.126 whiteboard (2)
    auto b = wb32_parse_cmdline("\"C:\\Program Files\\NetMeeting\\wb32.exe\" C:\\board.nmw");
    assert(b.appletId == NM_APPID_T126_WHITEBOARD);
    assert(std::strcmp(b.fileArg, "C:\\board.nmw") == 0);

    // 3. Quoted exe + "- " switch + .wht file -> Legacy 2.x whiteboard (3)
    auto c = wb32_parse_cmdline("\"wb32.exe\" - C:\\legacy.wht");
    assert(c.appletId == NM_APPID_OLD_WHITEBOARD);
    assert(std::strcmp(c.fileArg, "C:\\legacy.wht") == 0);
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

static void test_t120_tpkt_x224() {
    using namespace nm::t120;

    auto cr = build_x224_cr(0x1234);
    X224Packet pkt{};
    size_t consumed = 0;
    assert(parse_x224_tpkt(cr.data(), cr.size(), pkt, &consumed));
    assert(consumed == cr.size());
    assert(pkt.type == X224Type::ConnectionRequest);
    assert(pkt.srcRef == 0x1234);
    assert(pkt.dstRef == 0x0000);

    auto cc = build_x224_cc(0x1234, 0x5678);
    assert(parse_x224_tpkt(cc.data(), cc.size(), pkt, &consumed));
    assert(pkt.type == X224Type::ConnectionConfirm);
    assert(pkt.dstRef == 0x1234);
    assert(pkt.srcRef == 0x5678);

    std::vector<uint8_t> mcs = {0x7F, 0x65, 0x04, 0xDE, 0xAD, 0xBE, 0xEF};
    auto dt = build_x224_data(mcs, true);
    assert(parse_x224_tpkt(dt.data(), dt.size(), pkt, &consumed));
    assert(pkt.type == X224Type::Data);
    assert(pkt.eot == true);
    assert(pkt.payload == mcs);

    // Truncated packet must cleanly fail without overread
    assert(!parse_x224_tpkt(dt.data(), dt.size() - 1, pkt, &consumed));
}

int main() {
    test_wb32_cmdline();
    test_osi_escape_abi();
    test_t120_tpkt_x224();
    std::cout << "All NetMeeting 3.01 core tests passed.\n";
    return 0;
}
