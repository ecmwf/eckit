// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <cstddef>
#include <memory>
#include <ostream>
#include <tuple>
#include <utility>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/grid/regular/RegularXY.h"
#include "eckit/geo/range/GaussianLatitude.h"
#include "eckit/geo/range/Regular.h"
#include "eckit/geo/range/RegularXY.h"
#include "eckit/log/Log.h"
#include "eckit/testing/Test.h"
#include "eckit/types/FloatCompare.h"


#define EXPECT_APPROX(a, b) EXPECT(::eckit::types::is_approximately_equal<double>((a), (b), 1e-3))


namespace eckit::geo::test {


CASE("range::RegularXY") {
    SECTION("make_xy_range") {
        range::RegularXY range(1., -1., 2.);

        EXPECT(range.size() == 4);

        EXPECT_APPROX(range.a(), -1.);
        EXPECT_APPROX(range.b(), 2.);
        EXPECT_APPROX(range.inc(), 1.);

        const auto& values = range.values();

        EXPECT_APPROX(values[0], -1.);
        EXPECT_APPROX(values[1], 0.);
        EXPECT_APPROX(values[2], 1.);
        EXPECT_APPROX(values[3], 2.);
    }


    SECTION("irrational step (as space_view), without drift") {
        constexpr double inc = 2997.400223720893;

        // the end is included to a small fraction of the step (descending, and cropped)
        for (const auto& [a, b, size] : std::vector<std::tuple<double, double, size_t>>{
                 {0., 15. * inc, 16},
                 {0., 15. * inc * (1. - 1e-12), 16},
                 {0., 15. * inc - 0.5 * inc, 15},
                 {-356. * inc, (15. - 356.) * inc, 16},
             }) {
            range::RegularXY range(inc, a, b);
            EXPECT(range.size() == size);
            EXPECT(range.values()[size - 1] == a + static_cast<double>(size - 1) * inc);

            range::RegularXY reverse(-inc, b, a);
            EXPECT(reverse.size() == size);
        }

        std::unique_ptr<range::RegularXY> cropped(
            range::RegularXY(inc, 0., 15. * inc).make_cropped_range(inc, 10. * inc));
        EXPECT(cropped->size() == 10);
        EXPECT(cropped->a() == inc);
    }


    SECTION("grid::regular::RegularXY::RangeXY") {
        using test_t = std::pair<grid::regular::RegularXY::RangeXY, size_t>;

        for (const auto& range_size : {
                 test_t{{2474500., 2843500., 1000.}, 370},
                 test_t{{1064500., 1303500., 1000.}, 240},
                 test_t{{2439000., 2867000., 1000.}, 429},
                 test_t{{1040500., 1333500., 1000.}, 294},
                 test_t{{255500., 964500., 1000.}, 710},
                 test_t{{-159500., 479500., 1000.}, 640},

             }) {
            Log::info() << range_size.first.size() << " == " << range_size.second << std::endl;
            EXPECT(range_size.first.size() == range_size.second);
        }
    }
}


CASE("range::RegularLongitude") {
    SECTION("1") {
        const range::RegularLongitude range(1., -1., 2.);

        EXPECT(!range.periodic());
        EXPECT(range.size() == 4);
        EXPECT(range.a() == -1.);
        EXPECT(range.b() == 2.);

        const std::unique_ptr<range::RegularLongitude> cropped(range.make_cropped_range(0.5, 359.5));

        EXPECT(!cropped->periodic());
        EXPECT(cropped->size() == 2);
        EXPECT(cropped->a() == 1.);
        EXPECT(cropped->b() == 2.);
    }


    SECTION("2") {
        const range::RegularLongitude range(1., 0.5, 359.5, 0.5);

        EXPECT(range.periodic());
        EXPECT(range.size() == 360);

        const std::unique_ptr<range::RegularLongitude> cropped1(range.make_cropped_range(-1., 2.));

        EXPECT(!cropped1->periodic());
        EXPECT(cropped1->size() == 3);
    }


    SECTION("3") {
        struct test {
            double inc;
            double a;
            double b;
            double ref;
            bool periodic;
            std::vector<double> values;
        };

        for (const auto& test : std::vector<test>{
                 {1., -1., 2., -1., false, {-1, 0, 1, 2}},
                 {90., -90., 90., 0., false, {-90, 0, 90}},
                 {-90., 90., -90., 0., false, {90, 0, -90}},
                 {90., -180., 180., 0., true, {-180, -90, 0, 90}},
                 {45., -180., 180., 0., true, {-180, -135, -90, -45, 0, 45, 90, 135}},
                 {100., 0., 360., 0., true, {0, 100, 200, 300}},
                 // decreasing, periodic (from the lowest point)
                 {-90., 180., -180., 0., true, {90, 0, -90, -180}},
                 {-90., 360., 0., 0., true, {270, 180, 90, 0}},
                 {-45., 180., -180., 0., true, {135, 90, 45, 0, -45, -90, -135, -180}},
                 {-100., 360., 0., 0., true, {300, 200, 100, 0}},
             }) {
            range::RegularLongitude range(test.inc, test.a, test.b, test.ref);
            EXPECT(range.periodic() == test.periodic);
            EXPECT(range.size() == test.values.size());

            const auto& values = range.values();
            EXPECT(values.size() == test.values.size());

            for (auto a = test.values.begin(), b = values.begin(); a != test.values.end() && b != values.end();
                 ++a, ++b) {
                EXPECT_APPROX(*a, *b);
            }
        }
    }


    SECTION("4") {
        struct test {
            double inc;
            double a;
            double b;
            double ref;
        };

        for (const auto& test : std::vector<test>{
                 {1., 0., 360., 0.},
                 {1., 0., 360., 0.},
                 {1., 0.5, 359.5, 0.5},
                 {1., 0., 360., 0.5},
             }) {
            range::RegularLongitude range(test.inc, test.a, test.b, test.ref);
            EXPECT(range.periodic());
            EXPECT(range.size() == 360);
        }
    }


    SECTION("irregular") {
        for (const auto inc : {0.35, 0.7, 0.8, 1.4, 1.6}) {
            range::RegularLongitude range(inc, 0., 360.);
            EXPECT(range.periodic());
            EXPECT(range.shift() == 0.);
        }
    }


    SECTION("cropped to a single value") {
        const range::RegularLongitude range(11.25, 0., 360.);
        const std::unique_ptr<range::RegularLongitude> cropped(range.make_cropped_range(-7., 7.));

        EXPECT(cropped->size() == 1);
        EXPECT(cropped->a() == 0.);
        EXPECT(cropped->increment() == 11.25);
    }


    SECTION("degenerate") {
        // a single value, as given and of the increment given
        struct test_t {
            range::RegularLongitude range;
            double value;
            double increment;
        };

        const std::vector<test_t> tests{
            {range::RegularLongitude(1., 1., 1.), 1., 1.},        {range::RegularLongitude(2., 2., 2.), 2., 2.},
            {range::RegularLongitude(0., 2., 2.), 2., 0.},        {range::RegularLongitude(0., 2., 2., 1.), 2., 0.},
            {range::RegularLongitude(0.5, 2., 2., 0.1), 2., 0.5},  // not a multiple of the increment from ref
            {range::RegularLongitude(360., 0., 10.), 0., 360.},    // a single multiple of the increment, not periodic
        };
        for (const auto& test : tests) {
            const auto& range     = test.range;
            const auto& value     = test.value;
            const auto& increment = test.increment;
            EXPECT(range.size() == 1);
            EXPECT(range.values().front() == value);
            EXPECT(range.increment() == increment);
            EXPECT_NOT(range.periodic());
        }
    }


    SECTION("range [0, 360], cropped") {
        range::RegularLongitude range(10., 0., 360.);

        EXPECT(range.size() == 36);
        EXPECT(range.a() == 0.);
        EXPECT(range.b() == 360. - 10.);
        EXPECT(range.periodic());

        const std::unique_ptr<range::RegularLongitude> cropped1(range.make_cropped_range(-180., 180.));

        EXPECT(cropped1->size() == 36);
        EXPECT(cropped1->a() == -180.);
        EXPECT(cropped1->b() == 180. - 10.);
        EXPECT(cropped1->periodic());

        const std::unique_ptr<range::RegularLongitude> cropped2(range.make_cropped_range(-180., 170.));

        EXPECT(cropped2->size() == 36);
        EXPECT(cropped2->b() == 170.);
        EXPECT(cropped2->periodic());

        const std::unique_ptr<range::RegularLongitude> cropped3(range.make_cropped_range(-180., 160.));

        EXPECT(cropped3->size() == 36 - 1);
        EXPECT(cropped3->b() == 160.);
        EXPECT_NOT(cropped3->periodic());
    }


    SECTION("range [0, 180], cropped") {
        range::RegularLongitude range(10., 0., 180.);

        EXPECT(range.size() == 19);
        EXPECT_NOT(range.periodic());

        const std::unique_ptr<range::RegularLongitude> cropped1(range.make_cropped_range(1., 179.));

        EXPECT(cropped1->size() == 19 - 2);
        EXPECT(cropped1->a() == 10.);
        EXPECT(cropped1->b() == 170.);
        EXPECT_NOT(cropped1->periodic());

        const std::unique_ptr<range::RegularLongitude> cropped2(range.make_cropped_range(1., 170.));

        EXPECT(cropped2->size() == 19 - 2);
        EXPECT(cropped2->a() == 10.);
        EXPECT(cropped2->b() == 170.);
        EXPECT_NOT(cropped2->periodic());

        const std::unique_ptr<range::RegularLongitude> cropped3(range.make_cropped_range(-180., 180.));

        EXPECT(cropped3->size() == 19);
        EXPECT(cropped3->a() == 0.);
        EXPECT(cropped3->b() == 180.);
        EXPECT_NOT(cropped3->periodic());

        const std::unique_ptr<range::RegularLongitude> cropped4(range.make_cropped_range(-190., 170.));

        EXPECT(cropped4->size() == 19 - 1);
        EXPECT(cropped4->a() == 0.);
        EXPECT(cropped4->b() == 170.);
        EXPECT_NOT(cropped4->periodic());
    }
}


CASE("range::RegularLatitude") {

    SECTION("simple") {
        range::RegularLatitude range1(1., -90., 90., 0.5);

        EXPECT(range1.size() == 180);
        EXPECT(range1.a() == -89.5);
        EXPECT(range1.b() == 89.5);

        range::RegularLatitude range2(-1., 90., -90., 0.5);

        EXPECT(range2.size() == 180);
        EXPECT(range2.a() == 89.5);
        EXPECT(range2.b() == -89.5);
    }


    SECTION("irregular") {
        for (const auto inc : {0.35, 0.7, 0.8, 1.4, 1.6}) {
            range::RegularLatitude range(inc, 0., 90.);
            EXPECT(range.shift() == 0.);
        }
    }
}


CASE("range::GaussianLatitude") {
    std::vector<double> ref{59.44440828916676, 19.87571914744090, -19.87571914744090, -59.44440828916676};


    SECTION("decreasing") {
        auto global = range::GaussianLatitude(2, false);

        EXPECT(global.includesNorthPole() && global.includesSouthPole());
        EXPECT(global.size() == ref.size());

        size_t i = 0;
        for (const auto& test : global.values()) {
            EXPECT_APPROX(test, ref[i++]);
        }

        std::unique_ptr<range::GaussianLatitude> cropped1(global.make_cropped_range(50., -50.));
        EXPECT(cropped1->size() == 2);

        EXPECT_APPROX(cropped1->values()[0], ref[1]);
        EXPECT_APPROX(cropped1->values()[1], ref[2]);

        std::unique_ptr<range::GaussianLatitude> cropped2(global.make_cropped_range(59.445, -59.445));
        std::unique_ptr<range::GaussianLatitude> cropped3(global.make_cropped_range(59.444, -59.444));
        std::unique_ptr<range::GaussianLatitude> cropped4(global.make_cropped_range(59.444, -59.445));

        EXPECT(cropped2->size() == 4);
        EXPECT(cropped3->size() == 2);
        EXPECT(cropped4->size() == 3);

        std::unique_ptr<range::GaussianLatitude> cropped5(global.make_cropped_range(-59.444, -59.445));
        EXPECT(cropped5->size() == 1);

        EXPECT_APPROX(cropped5->values().front(), ref.back());

        std::unique_ptr<range::GaussianLatitude> cropped6(global.make_cropped_range(90., 0.));
        EXPECT(cropped6->size() == ref.size() / 2);

        EXPECT_APPROX(cropped6->values()[0], ref[0]);
        EXPECT_APPROX(cropped6->values()[1], ref[1]);

        auto crop_includes_poles = [&global](double north, double south) {
            std::unique_ptr<range::GaussianLatitude> cropped(
                dynamic_cast<range::GaussianLatitude*>(global.make_cropped_range(north, south)));
            ASSERT(cropped);
            return std::make_pair(cropped->includesNorthPole(), cropped->includesSouthPole());
        };

        EXPECT(crop_includes_poles(70., -60.) == std::make_pair(true, true));
        EXPECT(crop_includes_poles(60., -50.) == std::make_pair(true, false));
        EXPECT(crop_includes_poles(50., -50.) == std::make_pair(false, false));
    }


    SECTION("increasing") {
        std::vector<double> rev(ref.rbegin(), ref.rend());

        auto global = range::GaussianLatitude(2, true);
        EXPECT(global.size() == rev.size());

        size_t i = 0;
        for (const auto& test : global.values()) {
            EXPECT_APPROX(test, rev[i++]);
        }

        std::unique_ptr<range::GaussianLatitude> cropped1(global.make_cropped_range(-50., 50.));
        EXPECT(cropped1->size() == 2);

        EXPECT_APPROX(cropped1->values()[0], rev[1]);
        EXPECT_APPROX(cropped1->values()[1], rev[2]);

        std::unique_ptr<range::GaussianLatitude> cropped2(global.make_cropped_range(-59.445, 59.445));
        std::unique_ptr<range::GaussianLatitude> cropped3(global.make_cropped_range(-59.444, 59.444));
        std::unique_ptr<range::GaussianLatitude> cropped4(global.make_cropped_range(-59.445, 59.444));

        EXPECT(cropped2->size() == 4);
        EXPECT(cropped3->size() == 2);
        EXPECT(cropped4->size() == 3);

        std::unique_ptr<range::GaussianLatitude> cropped5(global.make_cropped_range(-59.445, -59.444));
        EXPECT(cropped5->size() == 1);

        EXPECT_APPROX(cropped5->values().front(), rev.front());

        std::unique_ptr<range::GaussianLatitude> cropped6(global.make_cropped_range(0., 90.));
        EXPECT(cropped6->size() == rev.size() / 2);

        EXPECT_APPROX(cropped6->values()[0], rev[2]);
        EXPECT_APPROX(cropped6->values()[1], rev[3]);

        auto crop_includes_poles = [&global](double north, double south) {
            std::unique_ptr<range::GaussianLatitude> cropped(
                dynamic_cast<range::GaussianLatitude*>(global.make_cropped_range(south, north)));
            ASSERT(cropped);
            return std::make_pair(cropped->includesNorthPole(), cropped->includesSouthPole());
        };

        EXPECT(crop_includes_poles(70., -60.) == std::make_pair(true, true));
        EXPECT(crop_includes_poles(60., -50.) == std::make_pair(true, false));
        EXPECT(crop_includes_poles(50., -50.) == std::make_pair(false, false));
    }
}


CASE("range::Regular") {
    struct test {
        double inc;
        size_t nlat;
        size_t nlon;
    };

    for (const auto& test : std::vector<test>{
             {30., 7, 12},         //
             {10., 19, 36},        //
             {5., 37, 72},         //
             {2.5, 73, 144},       //
             {2., 91, 180},        //
             {1.8, 101, 200},      //
             {1.6, 113, 225},      //
             {1.5, 121, 240},      //
             {1.4, 129, 258},      //
             {1.25, 145, 288},     //
             {1.2, 151, 300},      //
             {1., 181, 360},       //
             {0.9, 201, 400},      //
             {0.8, 225, 450},      //
             {0.75, 241, 480},     //
             {0.7, 257, 515},      //
             {0.6, 301, 600},      //
             {0.5, 361, 720},      //
             {0.4, 451, 900},      //
             {0.35, 515, 1029},    //
             {0.3, 601, 1200},     //
             {0.25, 721, 1440},    //
             {0.2, 901, 1800},     //
             {0.15, 1201, 2400},   //
             {0.125, 1441, 2880},  //
             {0.1, 1801, 3600},    //
             {0.05, 3601, 7200},   //
         }) {
        range::RegularLatitude lat(test.inc, -90., 90., 0.);
        EXPECT_APPROX(lat.increment(), test.inc);
        EXPECT(lat.size() == test.nlat);

        range::RegularLongitude lon(test.inc, 0., 360., 0.);
        EXPECT_APPROX(lon.increment(), test.inc);
        EXPECT(lon.size() == test.nlon);
    }
}


CASE("range::RegularLatitude, a single value") {
    // a single value, as given and of the increment given (eg. a grid of a single point, row or column)
    struct test_t {
        range::RegularLatitude range;
        double value;
        double increment;
    };

    const std::vector<test_t> tests{
        {range::RegularLatitude(0.5, 45., 45.), 45., 0.5},       {range::RegularLatitude(0., 45., 45.), 45., 0.},
        {range::RegularLatitude(0.5, 45., 44.), 45., 0.5},        // b not in the direction of the increment
        {range::RegularLatitude(1., 44.8, 45.7), 45., 1.},        // a single multiple of the increment
        {range::RegularLatitude(1., 45.3, 45.3), 45.3, 1.},       // as given (not a multiple of the increment)
        {range::RegularLatitude(1., 45.3, 45.3, 0.3), 45.3, 1.},  // a multiple of the increment, from the reference
    };
    for (const auto& test : tests) {
        const auto& range = test.range;
        const auto value  = test.value;

        EXPECT(range.size() == 1);
        EXPECT(range.increment() == test.increment);
        EXPECT_APPROX(range.values().front(), value);

        // cropped (in either direction): as is if within the crop, otherwise empty
        struct crop_t {
            double a;
            double b;
            size_t size;
        };

        const std::vector<crop_t> crops{
            {40., 50., 1}, {50., 40., 1}, {value, value, 1}, {45.8, 50., 0}, {40., 44.7, 0},
        };
        for (const auto& crop : crops) {
            std::unique_ptr<const range::Regular> cropped(range.make_cropped_range(crop.a, crop.b));
            EXPECT(cropped->size() == crop.size);
            EXPECT(cropped->increment() == (crop.size == 1 ? test.increment : 0.));
            if (crop.size == 1) {
                EXPECT_APPROX(cropped->values().front(), value);
            }
        }
    }
}


CASE("range::RegularLatitude, no values") {
    // no multiple of the increment (from the reference) within [a, b]
    const range::RegularLatitude none(1., 45.2, 45.7);
    EXPECT(none.size() == 0);
    EXPECT(none.values().empty());

    std::unique_ptr<const range::Regular> cropped(none.make_cropped_range(-90., 90.));
    EXPECT(cropped->size() == 0);
}


CASE("range::RegularLatitude, range::RegularLongitude: crops of their values (or none)") {
    const range::RegularLatitude lat(1., -90., 90.);
    const range::RegularLongitude lon(1., 0., 360.);
    EXPECT(lon.periodic());

    struct test_t {
        double a;
        double b;
    };

    // between values: none
    const std::vector<test_t> between{{10.2, 10.8}, {-10.8, -10.2}, {10.5, 10.5}};
    for (const auto& test : between) {
        std::unique_ptr<const range::Regular> cropped_lat(lat.make_cropped_range(test.a, test.b));
        EXPECT(cropped_lat->size() == 0);

        std::unique_ptr<const range::Regular> cropped_lon(lon.make_cropped_range(test.a, test.b));
        EXPECT(cropped_lon->size() == 0);
        EXPECT_NOT(cropped_lon->periodic());
    }

    // at a value (approximately), of any period for the longitudes: that value (a, at b)
    const std::vector<test_t> at_lat{{10., 10.}, {10. + 1e-12, 10.}, {-80., -80.}};
    for (const auto& test : at_lat) {
        std::unique_ptr<const range::Regular> cropped_lat(lat.make_cropped_range(test.a, test.a));
        EXPECT(cropped_lat->size() == 1);
        EXPECT_APPROX(cropped_lat->values().front(), test.b);
    }

    const std::vector<test_t> at_lon{{10., 10.}, {370., 10.}, {-350. + 1e-12, 10.}};
    for (const auto& test : at_lon) {
        std::unique_ptr<const range::Regular> cropped_lon(lon.make_cropped_range(test.a, test.a));
        EXPECT(cropped_lon->size() == 1);
        EXPECT_APPROX(cropped_lon->values().front(), test.b);
    }

    // within (approximately), the values at the bounds
    std::unique_ptr<const range::Regular> cropped(lat.make_cropped_range(10. - 1e-12, 20. + 1e-12));
    EXPECT(cropped->size() == 11);
    EXPECT_APPROX(cropped->a(), 10.);
    EXPECT_APPROX(cropped->b(), 20.);

    // latitudes are in [-90, 90]
    EXPECT_THROWS_AS(range::RegularLatitude(1., -91., 0.), exception::RangeError);
    EXPECT_THROWS_AS(range::RegularLatitude(1., 0., 91.), exception::RangeError);
}


CASE("range::RegularLatitude, poles") {
    // at the pole, or past it (by less than an increment); not short of it by an increment, or more
    struct test_t {
        range::RegularLatitude range;
        bool north;
        bool south;
    };

    const std::vector<test_t> cases{
        {range::RegularLatitude(1., -90., 90.), true, true},
        {range::RegularLatitude(1., -89.5, 89.5, 0.5), true, true},
        {range::RegularLatitude(1., 0., 89.), false, false},
        {range::RegularLatitude(1., -89., 0.), false, false},
        {range::RegularLatitude(-1., 89., 0.), false, false},
        {range::RegularLatitude(-1., 90., 0.), true, false},
    };
    for (const auto& test : cases) {
        EXPECT(test.range.includesNorthPole() == test.north);
        EXPECT(test.range.includesSouthPole() == test.south);
    }
}


CASE("range::Regular::adjust") {
    // up or down, to a value of the range (multiples of the increment from the reference)
    EXPECT(range::Regular::adjust(Fraction(5, 2), Fraction(1), Fraction(0), true) == 3);
    EXPECT(range::Regular::adjust(Fraction(5, 2), Fraction(1), Fraction(0), false) == 2);
    EXPECT(range::Regular::adjust(Fraction(-5, 2), Fraction(1), Fraction(0), true) == -2);
    EXPECT(range::Regular::adjust(Fraction(-5, 2), Fraction(1), Fraction(0), false) == -3);
    EXPECT(range::Regular::adjust(Fraction(2), Fraction(1), Fraction(0), true) == 2);
    EXPECT(range::Regular::adjust(Fraction(2), Fraction(1), Fraction(0), false) == 2);
    EXPECT(range::Regular::adjust(Fraction(0), Fraction(2), Fraction(1), true) == 1);
    EXPECT(range::Regular::adjust(Fraction(0), Fraction(2), Fraction(1), false) == -1);

    // within a precision, the value itself (of 30/128 degree, half an increment off the equator, as encoded to the
    // microdegree), otherwise as exact
    using range::Regular;
    const Fraction inc(30, 128);
    const Fraction half(15, 128);
    const double precision = 2e-6;
    EXPECT(Regular::adjust(Fraction(80.039062), inc, half, true, precision) == Fraction(10245, 128));
    EXPECT(Regular::adjust(Fraction(80.039063), inc, half, false, precision) == Fraction(10245, 128));
    EXPECT(Regular::adjust(Fraction(80.039065), inc, half, true, precision) == Fraction(10275, 128));
    EXPECT(Regular::adjust(Fraction(80.039063), inc, half, true, precision) == Fraction(10245, 128));
    EXPECT(Regular::adjust(Fraction(80.039063), inc, half, true) == Fraction(10245, 128) + inc);

    // ... unless the increment is too small to tell
    EXPECT(Regular::adjust(Fraction(1, 1000000), Fraction(3, 1000000), Fraction(0), false, precision) == 0);

    EXPECT_THROWS_AS(Regular::adjust(Fraction(1), Fraction(0), Fraction(0), true), AssertionFailed);

    // of the values as fractions
    EXPECT(Regular::adjust(2.5, 1., 0., true) == 3.);
    EXPECT(Regular::adjust(-2.5, 1., 0., false) == -3.);
    EXPECT(Regular::adjust(80.039062, 30. / 128., 15. / 128., true, precision) == 10245. / 128.);
    EXPECT(Regular::adjust(80.039063, 30. / 128., 15. / 128., true) == 10275. / 128.);
}


CASE("range::RegularLatitude: bounds encoded to the microdegree (MIR-351), of values within them") {
    // latitudes of 30/128 degree, half an increment off the equator (+-80.0390625), encoded to the microdegree
    using range::Regular;
    const Fraction inc(30, 128);
    const Fraction half(15, 128);
    const Fraction s(-80.039062);
    const Fraction n(80.039062);
    const double precision = 2e-6;

    EXPECT(range::RegularLatitude(inc, s, n, half).size() == 682);

    // ... including the values within the precision of the bounds (as encoded)
    range::RegularLatitude lat(inc, Regular::adjust(s, inc, half, true, precision),
                               Regular::adjust(n, inc, half, false, precision), half);
    EXPECT(lat.size() == 684);
    EXPECT(lat.af() == Fraction(-10245, 128));
    EXPECT(lat.bf() == Fraction(10245, 128));
}


CASE("range::RegularLatitude, range::RegularLongitude: as of a bounding box (MIR-390)") {
    // 89.9958333333, 0.004166666667, -89.9958333333, 359.995833333 (1/240 off the poles and Greenwich)
    const Fraction n(21599, 240);
    const Fraction w(1, 240);
    const Fraction s(-21599, 240);
    const Fraction e(86399, 240);
    const Fraction inc(1, 120);

    range::RegularLatitude lat(inc, s, n, s);
    EXPECT(lat.af() == s);
    EXPECT(lat.bf() == n);
    EXPECT(lat.size() == 21600);

    range::RegularLongitude lon(inc, w, e, w);
    EXPECT(lon.af() == w);
    EXPECT(lon.bf() == e);
    EXPECT(lon.size() == 43200);
    EXPECT(lon.periodic());
}


}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
