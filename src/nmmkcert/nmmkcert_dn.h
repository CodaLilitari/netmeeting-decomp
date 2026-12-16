#pragma once

#include <string>

// Exact X.500 Subject DN builder verified from nmmkcert.dll @ 0x6C201353..0x6C2013D4:
//   CN="<first> <last>"[, E="<email>"][, S="<cityOrState>"][, C="<country>"]
inline std::string nm_format_cert_subject_dn(const char *szFirstName,
                                             const char *szLastName,
                                             const char *szEmail,
                                             const char *szState,
                                             const char *szCountry) {
    const char *first = szFirstName ? szFirstName : "";
    const char *last  = szLastName  ? szLastName  : "";

    std::string dn = "CN=\"";
    dn += first;
    dn += ' ';
    dn += last;
    dn += '"';

    if (szEmail && szEmail[0] != '\0') {
        dn += ", E=\"";
        dn += szEmail;
        dn += '"';
    }
    if (szState && szState[0] != '\0') {
        dn += ", S=\"";
        dn += szState;
        dn += '"';
    }
    if (szCountry && szCountry[0] != '\0') {
        dn += ", C=\"";
        dn += szCountry;
        dn += '"';
    }
    return dn;
}
