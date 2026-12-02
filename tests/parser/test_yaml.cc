/*
 * (C) Copyright 1996- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation nor
 * does it submit to any jurisdiction.
 */

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <regex>

#include "eckit/eckit_config.h"

#include "eckit/config/YAMLConfiguration.h"
#include "eckit/filesystem/PathName.h"

#include "eckit/exception/Exceptions.h"
#include "eckit/log/JSON.h"
#include "eckit/parser/JSONParser.h"
#include "eckit/parser/YAMLParser.h"

#include "eckit/testing/Test.h"

using namespace std;
using namespace eckit;
using namespace eckit::testing;

namespace eckit::test {

//----------------------------------------------------------------------------------------------------------------------

static std::string toJSON(const Value& v) {
    std::ostringstream oss;
    JSON json(oss);
    json << v;
    return oss.str();
}

// CASE ( "test_eckit_yaml_1" ) {
//     Value v =  YAMLParser::decodeFile("2.1.yaml");
//     std::cout << "2.1.yaml " << v << std::endl;
//     std::cout << toJSON(v) << std::endl;

//     EXPECT( v.isList() );
//     EXPECT( v.size() == 3 );

//     EXPECT( v[0] == "Mark McGwire" );
//     EXPECT( v[1] == "Sammy Sosa" );
//     EXPECT( v[2] == "Ken Griffey" );

//     // EXPECT(toJSON(v) == "[\"Mark McGwire\",\"Sammy Sosa\",\"Ken Griffey\"]");

// }

CASE("test_eckit_yaml_2") {
    Value v = YAMLParser::decodeFile("2.2.yaml");
    std::cout << "2.2.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v.isOrderedMap());
    EXPECT(v.keys().size() == 3);

    EXPECT(v["hr"] == Value(65));
    EXPECT(v["avg"] == Value(0.278));
    EXPECT(v["rbi"] == Value(147));
}

CASE("test_eckit_yaml_3") {
    Value v = YAMLParser::decodeFile("2.3.yaml");
    std::cout << "2.3.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v.isOrderedMap());
    EXPECT(v.keys().size() == 2);

    EXPECT(v["american"].isList());
    EXPECT(v["american"].size() == 3);

    EXPECT(v["national"].isList());
    EXPECT(v["national"].size() == 3);
}

CASE("test_eckit_yaml_4") {
    Value v = YAMLParser::decodeFile("2.4.yaml");
    std::cout << "2.4.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v.isList());
    EXPECT(v.size() == 2);

    EXPECT(v[0].isOrderedMap());
    EXPECT(v[0].keys().size() == 3);

    EXPECT(v[1].isOrderedMap());
    EXPECT(v[1].keys().size() == 3);
}

CASE("test_eckit_yaml_5") {
    Value v = YAMLParser::decodeFile("2.5.yaml");
    std::cout << "2.5.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v.isList());
    EXPECT(v.size() == 3);

    EXPECT(v[0].isList());
    EXPECT(v[0].size() == 3);

    EXPECT(v[1].isList());
    EXPECT(v[1].size() == 3);


    EXPECT(v[2].isList());
    EXPECT(v[2].size() == 3);
}

CASE("test_eckit_yaml_6") {
    Value v = YAMLParser::decodeFile("2.6.yaml");
    std::cout << "2.6.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v.isOrderedMap());
    EXPECT(v.keys().size() == 2);

    EXPECT(v["Mark McGwire"].isOrderedMap());
    EXPECT(v["Mark McGwire"].keys().size() == 2);

    EXPECT(v["Sammy Sosa"].isOrderedMap());
    EXPECT(v["Sammy Sosa"].keys().size() == 2);
}

CASE("test_eckit_yaml_7") {
    Value v = YAMLParser::decodeFile("2.7.yaml");
    std::cout << "2.7.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

CASE("test_eckit_yaml_8") {
    Value v = YAMLParser::decodeFile("2.8.yaml");
    std::cout << "2.8.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

CASE("test_eckit_yaml_9") {
    Value v = YAMLParser::decodeFile("2.9.yaml");
    std::cout << "2.9.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

CASE("test_eckit_yaml_10") {
    Value v = YAMLParser::decodeFile("2.10.yaml");
    std::cout << "2.10.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

/*
CASE ( "test_eckit_yaml_11" ) {
    Value v =  YAMLParser::decodeFile("2.11.yaml");
    std::cout << "2.11.yaml " << v << std::endl;
        std::cout << toJSON(v) << std::endl;
            std::cout << toJSON(v) << std::endl;

}
*/

CASE("test_eckit_yaml_12") {
    Value v = YAMLParser::decodeFile("2.12.yaml");
    std::cout << "2.12.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}
/*
CASE ( "test_eckit_yaml_13" ) {
    Value v =  YAMLParser::decodeFile("2.13.yaml");
    std::cout << "2.13.yaml " << v << std::endl;
        std::cout << toJSON(v) << std::endl;
}
*/

CASE("test_eckit_yaml_14") {
    Value v = YAMLParser::decodeFile("2.14.yaml");
    std::cout << "2.14.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    std::cout << "----------" << std::endl;
    std::cout << v << std::endl;
    std::cout << "----------" << std::endl;

    EXPECT(v == "Mark McGwire's year was crippled by a knee injury.");
}

CASE("test_eckit_yaml_15") {
    Value v = YAMLParser::decodeFile("2.15.yaml");
    std::cout << "2.15.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    std::cout << "----------" << std::endl;
    std::cout << v << std::endl;
    std::cout << "----------" << std::endl;

    EXPECT(v ==
           "Sammy Sosa completed another fine season with great stats.\n\n  63 Home Runs\n  0.288 Batting "
           "Average\n\nWhat a year!\n");
}

CASE("test_eckit_yaml_16") {
    Value v = YAMLParser::decodeFile("2.16.yaml");
    std::cout << "2.16.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

// CASE ( "test_eckit_yaml_17" ) {
//     Value v =  YAMLParser::decodeFile("2.17.yaml");
//     std::cout << "2.17.yaml " << v << std::endl;
//         std::cout << toJSON(v) << std::endl;
// }

CASE("test_eckit_yaml_18") {
    Value v = YAMLParser::decodeFile("2.18.yaml");
    std::cout << "2.18.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

CASE("test_eckit_yaml_19") {
    Value v = YAMLParser::decodeFile("2.19.yaml");
    std::cout << "2.19.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;

    EXPECT(v["base8"] == Value(13579));
    EXPECT(v["base10"] == Value(13579));
    EXPECT(v["base16"] == Value(13579));
    EXPECT(v["base_8"] == Value(24680));
    EXPECT(v["base_10"] == Value(24680));
    EXPECT(v["base_16"] == Value(24680));
    EXPECT(v["zerobase10"] == Value(13579));
    EXPECT(v["plus-base10"] == Value(13579));
    EXPECT(v["minus-base10"] == Value(-13579));
    EXPECT(v["str-base8"] == Value("0o32413"));
    EXPECT(v["str-base10"] == Value("13579"));
    EXPECT(v["str-base16"] == Value("0x350b"));
    EXPECT(v["zero"] == Value(0));
    EXPECT(v["minus-zero"] == Value(0));
    EXPECT(v["plus-zero"] == Value(0));
}

CASE("test_eckit_yaml_20") {
    Value v = YAMLParser::decodeFile("2.20.yaml");
    std::cout << "2.20.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
    EXPECT(fabs((double)v["canonical"] - 1230.15) < 1.0e-7);
    EXPECT(fabs((double)v["exponential"] - 1230.15) < 1.0e-7);
    EXPECT(fabs((double)v["fixed"] - 1230.15) < 1.0e-7);
    EXPECT(isinf((double)v["infinity"]));
    EXPECT((double)v["infinity"] > 0.0);
    EXPECT(isinf((double)v["positive infinity"]));
    EXPECT((double)v["positive infinity"] > 0.0);
    EXPECT(isinf((double)v["negative infinity"]));
    EXPECT((double)v["negative infinity"] < 0.0);
    EXPECT(isnan((double)v["not a number"]));
    EXPECT(isnan((double)v["not a number lower"]));
    EXPECT(isnan((double)v["not a number upper"]));
}


CASE("test_eckit_yaml_21") {
    Value v = YAMLParser::decodeFile("2.21.yaml");
    std::cout << "2.21.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
    EXPECT(v["tilde-null"] == Value());
    EXPECT(v["lower-null"] == Value());
    EXPECT(v["cap-null"] == Value());
    EXPECT(v["upper-null"] == Value());
    EXPECT(v["lower-true"] == Value(true));
    EXPECT(v["cap-true"] == Value(true));
    EXPECT(v["upper-true"] == Value(true));
    EXPECT(v["y-true"] == Value(true));
    EXPECT(v["lower-false"] == Value(false));
    EXPECT(v["cap-false"] == Value(false));
    EXPECT(v["upper-false"] == Value(false));
    EXPECT(v["n-false"] == Value(false));
    EXPECT(v["string"] == Value("12345"));
}

CASE("test_eckit_yaml_21_extra") {

    // Associated with ECKIT-260:
    // Case test_eckit_yaml_21 caused problems, because "true"/"false" is interpreted as a bool (rather than string) and
    // comparators were broken. Here we check that these keys are interpreted and compared correctly.

    // null: ~
    // true: y
    // false: n
    // string: '12345'

    // Check decoding of true, false, null, etc.
    EXPECT(YAMLParser::decodeString("null").typeName() == "Nil");
    EXPECT(YAMLParser::decodeString("false").typeName() == "Bool");
    EXPECT(YAMLParser::decodeString("~").typeName() == "Nil");
    EXPECT(YAMLParser::decodeString("y").typeName() == "String");
    EXPECT(YAMLParser::decodeString("n").typeName() == "String");
    EXPECT(YAMLParser::decodeString("string").typeName() == "String");
    EXPECT(YAMLParser::decodeString("'12345'").typeName() == "String");
    EXPECT(YAMLParser::decodeString("\"42\"").typeName() == "String");

    EXPECT_EQUAL(YAMLParser::decodeString("42").typeName(), "Number");

    EXPECT(YAMLParser::decodeString("null") == Value());
    EXPECT(YAMLParser::decodeString("false") == Value(false));

    EXPECT(YAMLParser::decodeString("true").typeName() == "Bool");
    EXPECT(Value(true).typeName() == "Bool");
    EXPECT(Value(true) == Value(true));
    EXPECT(YAMLParser::decodeString("true") == YAMLParser::decodeString("true"));
    EXPECT(YAMLParser::decodeString("true") == Value(true));

    EXPECT(YAMLParser::decodeString("false").typeName() == "Bool");
    EXPECT(Value(false).typeName() == "Bool");
    EXPECT(Value(false) == Value(false));
    EXPECT(YAMLParser::decodeString("false") == YAMLParser::decodeString("false"));
    EXPECT(YAMLParser::decodeString("false") == Value(false));

    EXPECT(Value(false) != Value(true));
    EXPECT(YAMLParser::decodeString("false") != YAMLParser::decodeString("true"));
    EXPECT(YAMLParser::decodeString("false") != Value(true));

    EXPECT(Value(true) != Value(false));
    EXPECT(YAMLParser::decodeString("true") != YAMLParser::decodeString("false"));
    EXPECT(YAMLParser::decodeString("true") != Value(false));

    // Check ordering and comparisons
    EXPECT(Value() == Value());
    EXPECT(Value() < Value(true));
    EXPECT(Value() < Value(false));
    EXPECT(Value(false) == Value(false));
    EXPECT(Value(true) == Value(true));
    EXPECT(Value(false) < Value(true));
    EXPECT(!(Value(true) < Value(true)));
    EXPECT(!(Value(false) < Value(false)));
    EXPECT(Value("Something") == Value("Something"));
}

CASE("test_eckit_yaml_22") {
    Value v = YAMLParser::decodeFile("2.22.yaml");
    std::cout << "2.22.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}


// CASE ( "test_eckit_yaml_23" ) {
//     Value v =  YAMLParser::decodeFile("2.23.yaml");
//     std::cout << "2.23.yaml " << v << std::endl;
// std::cout << toJSON(v) << std::endl;
// }


// CASE ( "test_eckit_yaml_24" ) {
//     Value v =  YAMLParser::decodeFile("2.24.yaml");
//     std::cout << "2.24.yaml " << v << std::endl;
// std::cout << toJSON(v) << std::endl;
// }


CASE("test_eckit_yaml_25") {
    Value v = YAMLParser::decodeFile("2.25.yaml");
    std::cout << "2.25.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}


CASE("test_eckit_yaml_26") {
    Value v = YAMLParser::decodeFile("2.26.yaml");
    std::cout << "2.26.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}


CASE("test_eckit_yaml_27") {
    Value v = YAMLParser::decodeFile("2.27.yaml");
    std::cout << "2.27.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}


// CASE ( "test_eckit_yaml_28" ) {
//     Value v =  YAMLParser::decodeFile("2.28.yaml");
//     std::cout << "2.28.yaml " << v << std::endl;
//     std::cout << toJSON(v) << std::endl;
// }

// Verify that numeric literals are detected correctly
CASE("test_eckit_yaml_29") {
    EXPECT_EQUAL(YAMLParser::decodeString("1").typeName(), "Number");
    EXPECT_EQUAL(YAMLParser::decodeString("12").typeName(), "Number");
    EXPECT_EQUAL(YAMLParser::decodeString("1.").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".1").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".12").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.23").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("1e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".1e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".12e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.2e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.3e4").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.23e4").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("1e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".1e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".12e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.2e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.3e-4").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.23e-4").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("1e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".1e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".12e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.2e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.3e45").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.23e45").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("1e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".1e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString(".12e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.2e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("12.3e-45").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("1.23e-45").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("-1").typeName(), "Number");
    EXPECT_EQUAL(YAMLParser::decodeString("-12").typeName(), "Number");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.1").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.12").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.23").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("-1e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.1e2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.12e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.2e3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.3e4").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.23e4").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("-1e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.1e-2").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.12e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.2e-3").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.3e-4").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.23e-4").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("-1e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.1e23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.12e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.2e34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.3e45").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.23e45").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString("-1e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.1e-23").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-.12e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.2e-34").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-12.3e-45").typeName(), "Double");
    EXPECT_EQUAL(YAMLParser::decodeString("-1.23e-45").typeName(), "Double");

    EXPECT_EQUAL(YAMLParser::decodeString(".").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("e").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("e1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("e12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("e-1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("e-12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString(".e1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString(".e12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString(".e-1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString(".e-12").typeName(), "String");

    EXPECT_EQUAL(YAMLParser::decodeString("-.").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-e").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-e1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-e12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-e-1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-e-12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-.e1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-.e12").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-.e-1").typeName(), "String");
    EXPECT_EQUAL(YAMLParser::decodeString("-.e-12").typeName(), "String");
}

CASE("test_eckit_yaml_cfg_1") {
    Value v = YAMLParser::decodeFile("cfg.1.yaml");
    std::cout << "cfg.1.yaml " << v << std::endl;
    std::cout << toJSON(v) << std::endl;
}

#if eckit_HAVE_UNICODE
CASE("test_eckit_yaml_unicode") {
    Value v = YAMLParser::decodeFile("unicode.yaml");
    v.dump(std::cout) << std::endl;
    EXPECT(v["test1"] == v["test2"]);
}
#endif  // eckit_HAVE_UNICODE

CASE("test_eckit_yaml_comment_in_string") {
    Value v = YAMLParser::decodeFile("string.yaml");
    std::cout << toJSON(v) << std::endl;
    EXPECT(v["test1"] == "#fff");
    EXPECT(v["test2"] == "#aaa");

    std::string e = "starts here and continues here and more";

    EXPECT(v["test3"] == e);
    EXPECT(v["test4"][0] == e);
    EXPECT(v["test5"]["test6"] == e);

    EXPECT(v["test6"] == "Quotes in 'strings' are special");


    EXPECT(bool(v["bool1"]) == true);
    EXPECT(bool(v["bool2"]) == false);
    EXPECT(bool(v["bool3"]) == true);
    EXPECT(bool(v["bool4"]) == false);
    EXPECT(bool(v["bool5"]) == true);
    EXPECT(bool(v["bool6"]) == false);
}


/// @todo FIX this test

// CASE ( "test_eckit_yaml_key_with_space" ) {
//     Value v =  YAMLParser::decodeString("foo : bar");
//     EXPECT( v.contains("foo") );
//     EXPECT( v["foo"] == Value("bar") );
//}


#if __cplusplus > 199711L

CASE("test_eckit_ymal_text_1") {

    const char* text = R"YAML(
---
base: &base
    name: shared1
    address: shared2

foo: &foo
    <<: *base
    age: 10

bar: &bar
    <<: *base
    age: 20
)YAML";

    Value v = YAMLParser::decodeString(text);
    v.dump(std::cout) << std::endl;
}


CASE("test_eckit_yaml_text_2") {

    const char* text = R"YAML(
---
1: 2
)YAML";

    Value v = YAMLParser::decodeString(text);
    v.dump(std::cout) << std::endl;


    ValueMap m(v);

    EXPECT(v.keys()[0].isNumber());
}


CASE("test_eckit_yaml_text_3") {

    const char* text = R"YAML(
---
- '1'
- '2'
)YAML";

    Value v = YAMLParser::decodeString(text);
    v.dump(std::cout) << std::endl;
}


CASE("test_eckit_yaml_text_4") {

    const char* text = R"YAML(
---
165:
- 10u
- 10 metre u wind component
)YAML";

    Value v = YAMLParser::decodeString(text);
    v.dump(std::cout) << std::endl;
}


CASE("test_eckit_yaml_text_5") {

    {
        const char* text = "foo : bar";

        Value v = YAMLParser::decodeString(text);
        v.dump(std::cout) << std::endl;
        EXPECT(v["foo"] == Value("bar"));
    }

    // {
    //     const char* text = "'foo ': bar";

    //     Value v =  YAMLParser::decodeString(text);
    //     v.dump(std::cout) << std::endl;
    //     EXPECT(v["foo "] == Value("bar"));
    // }

    // {
    //     const char* text = "'foo ' : bar";

    //     Value v =  YAMLParser::decodeString(text);
    //     v.dump(std::cout) << std::endl;
    //     EXPECT(v["foo "] == Value("bar"));
    // }
}

// CASE("test_eckit_yaml_text_6") {

//     const char* text = R"YAML(
// ---
// foo:
//     bar: 1
//   spam: true
// )YAML";

//     EXPECT_THROWS_AS(YAMLParser::decodeString(text), eckit::SeriousBug);
// }


CASE("test_eckit_yaml_text_7") {

    const char* text = R"YAML(
---
a00: a zero
'a10': a ten
'a11': 'a eleven'
"a20": a twenty
"a21": "a twenty-one"
'30': thirty
"40": forty
"50":
  "51": fifty-one
'true': quoted true
"false": double quoted false
)YAML";

    Value v = YAMLParser::decodeString(text);
    v.dump(std::cout) << std::endl;
    EXPECT(v.isOrderedMap());
    EXPECT(v.keys().size() == 10);
    EXPECT(v["a00"] == Value("a zero"));
    EXPECT(v["a10"] == Value("a ten"));
    EXPECT(v["a11"] == Value("a eleven"));
    EXPECT(v["a20"] == Value("a twenty"));
    EXPECT(v["a21"] == Value("a twenty-one"));
    EXPECT(v["30"] == Value("thirty"));
    EXPECT(v["40"] == Value("forty"));
    EXPECT(v["50"]["51"] == Value("fifty-one"));
    EXPECT(v["true"] == Value("quoted true"));
    EXPECT(v["false"] == Value("double quoted false"));
}

#endif


//----------------------------------------------------------------------------------------------------------------------
// Error reporting

namespace {

/// Run f, expect it to throw exception type E, and return its message
template <typename E, typename F>
std::string catchMessage(F f) {
    try {
        f();
    }
    catch (const E& e) {
        std::cout << e.what() << std::endl;
        return e.what();
    }
    throw eckit::SeriousBug("Expected exception was not thrown");
}

bool contains(const std::string& s, const std::string& sub) {
    return s.find(sub) != std::string::npos;
}

struct EnvGuard {
    EnvGuard(const EnvGuard&)            = delete;
    EnvGuard& operator=(const EnvGuard&) = delete;

    std::string name_;
    bool had_;
    std::string old_;
    EnvGuard(const char* name, const char* value) : name_(name), had_(std::getenv(name) != nullptr) {
        if (had_) {
            old_ = std::getenv(name);
        }
        if (value) {
            ::setenv(name, value, 1);
        }
        else {
            ::unsetenv(name);
        }
    }
    ~EnvGuard() {
        if (had_) {
            ::setenv(name_.c_str(), old_.c_str(), 1);
        }
        else {
            ::unsetenv(name_.c_str());
        }
    }
};

}  // namespace

CASE("yaml error: unknown alias reports line and column") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", "0");
    const char* text = "\nfoo: 1\nbar: *missing\n";
    // Exception type is unchanged (UserError), only the message is improved
    auto msg = catchMessage<eckit::UserError>([&] { YAMLParser::decodeString(text); });
    EXPECT(contains(msg, "YAML parse error at line 3, column 6: unknown alias '*missing'"));
}

CASE("yaml error: bad indentation reports location of offending item") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", "0");
    const char* text = "foo: 1\n- x\n";
    // Exception type is unchanged (SeriousBug), only the message is improved
    auto msg = catchMessage<eckit::SeriousBug>([&] { YAMLParser::decodeString(text); });
    EXPECT(contains(msg, "YAML parse error at line 2, column 1: unexpected sequence entry '-'"));
    EXPECT(contains(msg, "key 'foo'"));
}

CASE("yaml error: file name is reported") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", "0");
    const std::string path = "eckit_test_yaml_error.yaml";
    {
        std::ofstream out(path);
        out << "a: 1\nb: *nope\n";
    }
    auto msg = catchMessage<eckit::UserError>([&] { YAMLParser::decodeFile(path); });
    std::remove(path.c_str());
    EXPECT(contains(msg, "YAML parse error in " + PathName(path).fullName().asString() + " at line 2, column 4"));
}

CASE("yaml error: file name is reported via YAMLConfiguration") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", "0");
    const std::string path = "eckit_test_yaml_config_error.yaml";
    {
        std::ofstream out(path);
        out << "a: 1\nb: *nope\n";
    }
    auto msg = catchMessage<eckit::UserError>([&] { YAMLConfiguration conf{PathName{path}}; });
    std::remove(path.c_str());
    EXPECT(contains(msg, "YAML parse error in " + PathName(path).fullName().asString() + " at line 2, column 4"));
}

CASE("json error: trailing garbage reports line and column") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", "0");
    try {
        JSONParser::decodeString("{\"a\": 1} x");
        EXPECT(false);
    }
    catch (const StreamParser::Error& e) {
        std::cout << e.what() << std::endl;
        EXPECT_EQUAL(e.line(), 1);
        EXPECT_EQUAL(e.column(), 10);
        EXPECT(std::string(e.what()).rfind("JSON parse error at line 1, column 10: unexpected 'x' after end of document",
                                           0) == 0);
    }
}

CASE("json: digits separated by spaces are read as one number (existing behaviour)") {
    // Pre-existing parser behaviour that must be preserved: "1 2" is parsed as 12
    Value v = JSONParser::decodeString("1 2");
    EXPECT(v == Value(12));
}

CASE("parse error decoration with and without rank") {
    EnvGuard deco("ECKIT_EXCEPTION_DECORATION", nullptr);
    const char* text = "a: *missing\n";

    std::vector<std::unique_ptr<EnvGuard>> clear;
    for (const char* var : {"OMPI_COMM_WORLD_RANK", "PMI_RANK", "PMIX_RANK", "SLURM_PROCID", "MV2_COMM_WORLD_RANK"}) {
        clear.emplace_back(new EnvGuard(var, nullptr));
    }

    const std::regex noRank(R"(\[ERROR\]\[\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\]\[eckit::[^\]]+\]\[[^\]:]+\] YAML parse error at line 1, column 4: )");
    auto m1 = catchMessage<eckit::UserError>([&] { YAMLParser::decodeString(text); });
    EXPECT(std::regex_search(m1, noRank));

    {
        EnvGuard rank("SLURM_PROCID", "42");
        const std::regex withRank(R"(\[ERROR\]\[[^\]]+\]\[eckit::[^\]]+\]\[[^\]:]+::42\] YAML parse error)");
        auto m2 = catchMessage<eckit::UserError>([&] { YAMLParser::decodeString(text); });
        EXPECT(std::regex_search(m2, withRank));
    }
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::test

int main(int argc, char** argv) {
    return run_tests(argc, argv);
}
