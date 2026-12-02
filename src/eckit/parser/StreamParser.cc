/*
 * (C) Copyright 1996- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation nor
 * does it submit to any jurisdiction.
 */

/// @author Baudouin Raoult
/// @author Tiago Quintino
/// @date Sep 2012

#include "eckit/parser/StreamParser.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <sstream>

#include "eckit/eckit_version.h"
#include "eckit/runtime/Main.h"


namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

StreamParser::StreamParser(std::istream& in, bool comments, const char* comment) :
    line_(0), pos_(0), comments_(comments), in_(in) {
    while (*comment) {
        comment_.insert(*comment++);
    }
}

char StreamParser::_get() {
    char c = 0;
    in_.get(c);
    pos_++;
    if (c == '\n' || c == '\r') {
        line_++;
        pos_ = 0;
        if (c == '\r' && in_.peek() == '\n') {
            in_.get(c);
        }
    }
    return c;
}


char StreamParser::_peek() {
    char c = in_.peek();
    if (c == '\r') {
        c = '\n';
    }
    return c;
}

bool StreamParser::_eof() {
    return in_.eof();
}

void StreamParser::putback(char c) {
    in_.putback(c);
}

char StreamParser::peek(bool spaces) {
    for (;;) {
        char c = _peek();

        if (_eof()) {
            return 0;
        }

        if (comments_ && comment_.find(c) != comment_.end()) {
            while (_peek() != '\n' && !_eof()) {
                _get();
            }
            if (_eof()) {
                return 0;
            }
            return peek(spaces);
        }

        if (spaces || !isspace(c)) {
            //            std::cout << "peek(" << c << ")" << std::endl;
            return c;
        }
        //            std::cout << "skip(" << c << ")" << std::endl;
        _get();
    }
}

char StreamParser::next(bool spaces) {
    for (;;) {
        char c = _get();
        if (_eof()) {
            error("unexpected end of input");
        }

        if (comments_ && comment_.find(c) != comment_.end()) {
            while (_peek() != '\n' && !_eof()) {
                _get();
            }
            if (_eof()) {
                error("unexpected end of input");
            }
            return next(spaces);
        }

        if (spaces || !isspace(c)) {
            //            std::cout << "next(" << c << ")" << std::endl;
            return c;
        }
    }
}

namespace {

bool decorationEnabled() {
    const char* e = std::getenv("ECKIT_EXCEPTION_DECORATION");
    return !(e && (std::string(e) == "0" || std::string(e) == "false" || std::string(e) == "off"));
}

std::string mpiRank() {
    for (const char* var : {"OMPI_COMM_WORLD_RANK", "PMI_RANK", "PMIX_RANK", "SLURM_PROCID", "MV2_COMM_WORLD_RANK"}) {
        const char* v = std::getenv(var);
        if (v && *v) {
            return v;
        }
    }
    return {};
}

std::string decoration() {
    std::ostringstream oss;

    char buf[32] = {0};
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    ::localtime_r(&now, &tm);
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);

    std::string sha = eckit_git_sha1();
    sha             = sha.empty() ? std::string(eckit_version_str()) : sha.substr(0, 7);

    std::string host;
    try {
        host = Main::hostname();
    }
    catch (...) {
        host = "unknown";
    }

    oss << "[ERROR][" << buf << "][eckit::" << sha << "][" << host;
    std::string rank = mpiRank();
    if (!rank.empty()) {
        oss << "::" << rank;
    }
    oss << "] ";
    return oss.str();
}

std::string formatError(const std::string& what, size_t line, size_t column, const std::string& source,
                        const std::string& format) {
    std::ostringstream oss;
    if (decorationEnabled()) {
        oss << decoration();
    }
    oss << (format.empty() ? "Parse" : format + " parse") << " error";
    if (!source.empty()) {
        oss << " in " << source;
    }
    if (line) {
        oss << " at line " << line;
        if (column) {
            oss << ", column " << column;
        }
    }
    oss << ": " << what;
    return oss.str();
}

}  // namespace

std::string StreamParser::errorMessage(const std::string& what, size_t line, size_t column) const {
    return formatError(what, line, column, source_, formatName());
}

std::string StreamParser::describe(char c) {
    switch (c) {
        case 0:
            return "end of input";
        case '\n':
            return "end of line";
        case '\t':
            return "tab";
        case ' ':
            return "space";
        default:
            break;
    }
    if (std::isprint(static_cast<unsigned char>(c))) {
        return std::string("'") + c + "'";
    }
    std::ostringstream oss;
    oss << "character 0x" << std::hex << static_cast<int>(static_cast<unsigned char>(c));
    return oss.str();
}

void StreamParser::error(const std::string& what) const {
    error(what, line_ + 1, pos_ + 1);
}

void StreamParser::error(const std::string& what, size_t line, size_t column) const {
    throw StreamParser::Error(what, line, column, source_, formatName());
}

void StreamParser::consume(char c) {
    char n = next();
    if (c != n) {
        error("expected " + describe(c) + " but found " + describe(n));
    }
}

void StreamParser::consume(const char* p) {
    while (*p) {
        consume(*p++);
    }
}


StreamParser::Error::Error(const std::string& what, size_t line) : Error(what, line, 0) {}

StreamParser::Error::Error(const std::string& what, size_t line, size_t column, const std::string& source,
                           const std::string& format) :
    Exception(what), message_(what), source_(source), line_(line), column_(column) {
    reason(formatError(what, line, column, source, format));
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit
