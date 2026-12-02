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

#ifndef eckit_StreamParser_h
#define eckit_StreamParser_h

#include <set>
#include <string>

#include "eckit/exception/Exceptions.h"

namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

class StreamParser {

public:  // types

    /// Parse error carrying the location of the problem.
    ///
    /// what() returns a decorated, human readable message, e.g.
    ///   [ERROR][2026-12-02 14:03:27][eckit::a1b2c3d][host::3] YAML parse error in f.yaml at line 12, column 5: ...
    /// The decoration can be disabled by setting ECKIT_EXCEPTION_DECORATION=0.
    class Error : public Exception {
    public:

        Error(const std::string& what, size_t line = 0);
        Error(const std::string& what, size_t line, size_t column, const std::string& source = "",
              const std::string& format = "");

        size_t line() const { return line_; }
        size_t column() const { return column_; }
        const std::string& source() const { return source_; }
        const std::string& message() const { return message_; }

    private:

        std::string message_;
        std::string source_;
        size_t line_   = 0;
        size_t column_ = 0;
    };

public:  // methods

    StreamParser(std::istream& in, bool comments = false, const char* comment = "#");

    StreamParser(const StreamParser&)            = delete;
    StreamParser& operator=(const StreamParser&) = delete;
    StreamParser(StreamParser&&)                 = delete;
    StreamParser& operator=(StreamParser&&)      = delete;

    virtual ~StreamParser() = default;

    char peek(bool spaces = false);
    char next(bool spaces = false);

    void consume(char);
    void consume(const char*);

    void expect(const char*);
    void putback(char);

    size_t line() const { return line_; };
    size_t column() const { return pos_; };

    /// Name of the input (e.g. file path), reported in error messages
    void source(const std::string& s) { source_ = s; }
    const std::string& source() const { return source_; }

    /// Name of the format (e.g. "YAML", "JSON"), reported in error messages
    virtual const char* formatName() const { return ""; }

    /// Build a located, decorated error message (1-based line/column) without throwing.
    /// Useful to keep the original exception type while improving the message.
    std::string errorMessage(const std::string& what, size_t line, size_t column) const;

    /// Throw an Error located at the current position
    [[noreturn]] void error(const std::string& what) const;

    /// Throw an Error located at the given position (1-based)
    [[noreturn]] void error(const std::string& what, size_t line, size_t column) const;

protected:  // methods

    /// Human readable description of a character for error messages
    static std::string describe(char c);

protected:  // members

    size_t line_;
    size_t pos_;
    bool comments_;
    std::string source_;

private:  // members

    std::istream& in_;

    std::set<char> comment_;

    char _get();
    char _peek();
    bool _eof();
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit

#endif
