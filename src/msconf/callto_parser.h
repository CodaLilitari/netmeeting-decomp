#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <string>

namespace nm::callto {

// Parsed representation of a NetMeeting 3.01 `callto:` URI:
//   callto:[//]<address>[+param1=val1[+param2=val2...]]
// Examples:
//   callto:192.168.1.42+type=ip
//   callto:ils.example.org/user@example.org+type=directory+security=required
//   callto:10.0.0.5+displayName=Alice
struct CallToUri {
    std::string address;
    std::string type;        // ip | directory | phone | host | (empty = auto)
    std::string displayName; // +displayName=...
    std::string security;    // +security=required|optional|none
    std::map<std::string, std::string> extras;
};

// Parsed representation of a NetMeeting `.cnf` SpeedDial / ConferenceShortcut INI file.
struct ConferenceShortcut {
    std::string address;
    std::string confName;
    std::string remoteConfName;
    uint32_t    callFlags = 0;
    std::string transport;
};

inline std::string to_lower_ascii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

inline bool parse_callto_uri(const std::string &raw, CallToUri &out) {
    if (raw.empty()) {
        return false;
    }
    std::string s = raw;
    // Strip optional "callto:" scheme (case-insensitive)
    if (s.size() >= 7 && to_lower_ascii(s.substr(0, 7)) == "callto:") {
        s = s.substr(7);
    }
    // Strip optional leading "//"
    if (s.size() >= 2 && s[0] == '/' && s[1] == '/') {
        s = s.substr(2);
    }
    if (s.empty()) {
        return false;
    }

    out = CallToUri{};
    size_t plus = s.find('+');
    out.address = (plus == std::string::npos) ? s : s.substr(0, plus);
    if (out.address.empty()) {
        return false;
    }

    while (plus != std::string::npos) {
        size_t start = plus + 1;
        size_t next = s.find('+', start);
        std::string token = (next == std::string::npos)
            ? s.substr(start) : s.substr(start, next - start);
        size_t eq = token.find('=');
        if (eq != std::string::npos) {
            std::string k = token.substr(0, eq);
            std::string v = token.substr(eq + 1);
            std::string kl = to_lower_ascii(k);
            if (kl == "type") {
                out.type = to_lower_ascii(v);
            } else if (kl == "displayname") {
                out.displayName = v;
            } else if (kl == "security") {
                out.security = to_lower_ascii(v);
            } else {
                out.extras[k] = v;
            }
        }
        plus = next;
    }
    return true;
}

inline std::string format_callto_with_display(const std::string &address,
                                              const std::string &displayName) {
    // Matches msconf.dll NewMediaPhone @ 0x6A606663 ("+displayName=")
    if (displayName.empty()) {
        return address;
    }
    return address + "+displayName=" + displayName;
}

} // namespace nm::callto
