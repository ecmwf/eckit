// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <cmath>
#include <limits>
#include <utility>

#include "eckit/exception/Exceptions.h"
#include "eckit/log/Log.h"
#include "eckit/types/Fraction.h"
#include "eckit/utils/Translator.h"

#include "eckit/testing/Test.h"

namespace eckit::test {

auto& LOG = Log::info();

//----------------------------------------------------------------------------------------------------------------------

CASE("Constructing fractions") {
    // 0

    EXPECT(Fraction(0, 1) == Fraction());

    EXPECT_THROWS_AS(Fraction(0, 0), std::exception);  // this prints a backtrace wi Assertion failed

    // negative number

    EXPECT(Fraction(-1, 2) == Fraction(3, -6));

    // decimals

    EXPECT(Fraction(0.16) == Fraction(16, 100));
    EXPECT(Fraction(0.1616) == Fraction(1616, 10000));

    // 5 / 7

    EXPECT(Fraction(0.714285) != Fraction(5, 7));

    EXPECT(Fraction(0.7142857142) != Fraction(5, 7));

    EXPECT(Fraction(0.71428571428) == Fraction(5, 7));
    EXPECT(Fraction(0.714285714285) == Fraction(5, 7));
    EXPECT(Fraction(0.714285714286) == Fraction(5, 7));

    EXPECT(Fraction(0.714285714285714285) == Fraction(5, 7));

    // 1 / 6

    EXPECT(Fraction(0.166) != Fraction(1, 6));
    EXPECT(Fraction(0.1666) != Fraction(1, 6));
    EXPECT(Fraction(0.16666) != Fraction(1, 6));
    EXPECT(Fraction(0.166666) != Fraction(1, 6));
    EXPECT(Fraction(0.1666666) != Fraction(1, 6));
    EXPECT(Fraction(0.16666666) != Fraction(1, 6));
    EXPECT(Fraction(0.166666666) != Fraction(1, 6));

    EXPECT(Fraction(0.16666666666) == Fraction(1, 6));
    EXPECT(Fraction(0.166666666666) == Fraction(1, 6));
    EXPECT(Fraction(0.1666666666666) == Fraction(1, 6));
    EXPECT(Fraction(0.16666666666666) == Fraction(1, 6));
    EXPECT(Fraction(0.166666666666666) == Fraction(1, 6));
    EXPECT(Fraction(0.1666666666666666) == Fraction(1, 6));

    // 1 / 3

    EXPECT(Fraction(0.3333333333) == Fraction(1, 3));

    EXPECT(Fraction(0.3333333333333333) == Fraction(1, 3));

    // 1 / 1

    EXPECT(Fraction(0.9999999999999999) == Fraction(1, 1));
    EXPECT(Fraction(0.9999999999999999) == Fraction(10, 10));

    // 7 / 10..

    EXPECT(Fraction(0.7) == Fraction(7, 10));
    EXPECT(Fraction(0.07) == Fraction(7, 100));
    EXPECT(Fraction(0.0000007) == Fraction(7, 10000000));

    // of many digits (e.g. angles to the microdegree): the last convergent within the limits, not one rescaled

    EXPECT(Fraction(-89.583334) == Fraction(-44791667, 500000));
    EXPECT(Fraction(89.995834) == Fraction(44997917, 500000));
    EXPECT(Fraction(359.995834) == Fraction(179997917, 500000));
    EXPECT(Fraction(-179.999999) == Fraction(-179999999, 1000000));

    // ... and of a numerator or denominator at the limit (were rescaled: the limit threw, its inverse was zero)
    {
        const auto limit = Fraction::max_denominator();
        EXPECT(Fraction(static_cast<double>(limit)) == Fraction(limit, 1));
        EXPECT(Fraction(1. / static_cast<double>(limit)) == Fraction(1, limit));
    }

    // ... without signed overflow on the way (e.g. this GRIB increment), and of infinite or too large values throwing
    {
        volatile double vInf = std::numeric_limits<double>::infinity();
        const double inf     = vInf;

        EXPECT(Fraction(0.0001024) == Fraction(8, 78125));
        EXPECT_THROWS_AS(Fraction{inf}, BadValue);
        EXPECT_THROWS_AS(Fraction{-inf}, BadValue);

        // the maximum as a double is rounded up, beyond value_type
        const auto beyond = static_cast<double>(std::numeric_limits<Fraction::value_type>::max());
        EXPECT_THROWS_AS(Fraction{beyond}, BadValue);
        EXPECT_THROWS_AS(Fraction{2. * beyond}, BadValue);
    }

    // operations

    EXPECT(Fraction(1, 3) + Fraction(2, 3) == Fraction(10, 10));
    EXPECT(Fraction(1, 3) - Fraction(2, 6) == Fraction(0, 10));

    EXPECT(Fraction(1, 3) * 3 == Fraction(1));

    EXPECT(-Fraction(1, 3) == Fraction(1, -3));

    EXPECT(2 * Fraction(1, 3) == Fraction(2, 3));

    Fraction a(1, 3);
    Fraction b(3, 28);
    EXPECT(a + b == Fraction(37, 84));
    EXPECT(a - b == Fraction(19, 84));
    EXPECT(a * b == Fraction(1, 28));
    EXPECT(a / b == Fraction(28, 9));

    EXPECT(a > b);
    EXPECT(a != b);
    EXPECT_NOT(a < b);
    EXPECT_NOT(a == b);

    EXPECT(Fraction("1/3") == Fraction(1, 3));
    EXPECT(double(Fraction("1/3")) == 1.0 / 3.0);

    EXPECT(Fraction("1") == Fraction(1));
    EXPECT(Fraction("1.2") == Fraction(12, 10));
    EXPECT(Fraction("1e-6") == Fraction(1, 1000000));
    EXPECT(Fraction("1e+6") == Fraction(1000000, 1));
    EXPECT(Fraction("1.2e+6") == Fraction(1200000, 1));

    EXPECT(Fraction(M_PI) > Fraction(M_E));
    EXPECT(Fraction(M_E) > Fraction(M_SQRT2));

    LOG << "pi = " << (M_PI - double(Fraction(M_PI))) << std::endl;
    LOG << "e = " << (M_E - double(Fraction(M_E))) << std::endl;
    LOG << "sqrt2 = " << (M_SQRT2 - double(Fraction(M_SQRT2))) << std::endl;

    // EXPECT(Fraction(M_PI), Fraction(1200000, 1));
    {
        Fraction west(-12);
        Fraction east(1.2);
        Fraction increment(1.2);

        Fraction f(west);
        while (f < east) {
            f += increment;
        }
        EXPECT(f == east);
    }

    {
        Fraction west("-77");
        Fraction east("7");
        Fraction increment("0.7");

        Fraction f(west);
        while (f < east) {
            f += increment;
        }
        EXPECT(f == east);
    }


    EXPECT(Fraction(241.85) / Fraction(0.175) == 1382);
    EXPECT(Fraction(284.025) / Fraction(0.175) == 1623);


    // EXPECT(Fraction(5, 3).intergralPart() == 1);
    // EXPECT(Fraction(5, 3).decimalPart() == Fraction(1, 3));
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Convergent exactly at the numerator limit") {
    const auto limit   = Fraction::max_denominator();
    const double value = static_cast<double>(limit) / 3.;

    EXPECT_EQUAL(Fraction(value), Fraction(limit, 3));
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Overflow during comparisons") {
    {
        Fraction A(5934563467713522511, 13567822205000000);  // 437.39985519021053
        Fraction B(8624662771, 19718023);                    // 437.3999751902105

        EXPECT(A < B);
        EXPECT(A <= B);
        EXPECT(A != B);
        EXPECT(B > A);
        EXPECT(B >= A);
    }

    {
        constexpr auto MAX = std::numeric_limits<Fraction::value_type>::max();

        Fraction A(MAX - 6, MAX - 1);
        Fraction B(MAX - 2, MAX - 1);

        LOG << MAX - 6 << " ?= " << static_cast<double>(MAX - 6) << std::endl;
        LOG << MAX - 2 << " ?= " << static_cast<double>(MAX - 2) << std::endl;

        /// @note this demonstrates that numerators/denominators have a lossy representation in double
        EXPECT(double(MAX - 6) == double(MAX - 2));

        EXPECT(A != B);

        /// @note these fail due to the lossy conversion to double of numerators/denominators
        //    EXPECT(A <  B);
        //    EXPECT(A <= B);
        //    EXPECT(B >  A);
        //    EXPECT(B >= A);

        LOG << "Max denominator" << Fraction::max_denominator() << std::endl;

        Fraction U(1, 1);

        /// @note these fail due to the lossy conversion to double of numerators/denominators

        EXPECT(A != U);
        EXPECT(A < U);
        EXPECT(A <= U);
        EXPECT(U > A);
        EXPECT(U >= A);

        EXPECT(B != U);
        EXPECT(B < U);
        EXPECT(B <= U);
        EXPECT(U > B);
        EXPECT(U >= B);
    }
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Regression (Fraction <=> Fraction)") {

    Fraction A(-34093871309, 378680550);  // -90.033331
    Fraction B(-12621809, 378680550);     //  -0.3333102

    EXPECT(A < B);
    EXPECT(A <= B);
    EXPECT(A != B);
    EXPECT(B > A);
    EXPECT(B >= A);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Regression (double <=> Fraction)") {

    double A(253.07432399999999006467987783253);
    Fraction B(/*253.07435716708162*/ 1591682572, 6289387);

    EXPECT(A < B);
    EXPECT(A <= B);
    EXPECT(A != B);
    EXPECT(B > A);
    EXPECT(B >= A);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Regression (Fraction <=> double)") {

    Fraction A(/*-253.07435716708162*/ -1591682572, 6289387);
    double B(-253.07432399999999006467987783253);

    EXPECT(A < B);
    EXPECT(A <= B);
    EXPECT(A != B);
    EXPECT(B > A);
    EXPECT(B >= A);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Values known to have problematic conversion to fraction") {
    auto values = std::vector<double>{19.011363983154297, 0.47718059708975263};
    for (auto value : values) {

        LOG << "Test " << value << "..." << std::endl;

        auto frac = Fraction(value);
        LOG << "Test " << value << " = " << frac << std::endl;

        EXPECT_NOT_EQUAL(frac.denominator(), 0);
    }
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Fraction safe conversion") {
    constexpr auto safe = static_cast<unsigned long long>(std::numeric_limits<Fraction::value_type>::max());
    EXPECT_NO_THROW(Fraction{safe});

    constexpr auto unsafe = safe + 1;
    EXPECT_THROWS_AS(Fraction{unsafe}, BadCast);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Fraction inverse") {

    for (const auto& test : {
             std::make_pair(Fraction{1, 2}, Fraction{2, 1}),
             std::make_pair(Fraction{1, 3}, Fraction{3, 1}),
         }) {

        LOG << "Test (" << test.first << ")**-1 = " << test.second << std::endl;
        EXPECT(test.first.inverse() == test.second);

        LOG << "Test " << test.first << " = (" << test.second << ")**-1" << std::endl;
        EXPECT(test.first == test.second.inverse());
    }

    Fraction zero(0);
    LOG << "Test (" << zero << ")**-1 (throw BadValue)" << std::endl;
    EXPECT_THROWS_AS(zero.inverse(), BadValue);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("Fraction from NaN") {
    // NaN only known at runtime, guards against std::isnan being optimised away (e.g. IntelLLVM finite-math-only)
    volatile double vNaN = std::numeric_limits<double>::quiet_NaN();
    const double nan     = vNaN;

    EXPECT_THROWS_AS(Fraction{nan}, AssertionFailed);
    EXPECT_THROWS_AS(Fraction{"nan"}, AssertionFailed);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("String to double to fraction to double to string") {
    Translator<std::string, double> s2d;

    std::string s("-17.9229");

    Fraction f(s2d(s));

    std::ostringstream oss;
    oss << double(f);

    EXPECT(oss.str() == s);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::test

int main(int argc, char** argv) {
    eckit::test::LOG.precision(16);

    return eckit::testing::run_tests(argc, argv);
}
