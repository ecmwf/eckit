// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Point.h"
#include "eckit/testing/Test.h"


namespace eckit::geo::test {


CASE("points_equal") {
    auto r(PointLonLat::make(-10., -91.));
    EXPECT(points_equal(r, r.antipode().antipode()));

    for (Point a1 : {PointLonLat{-180., 0.}, PointLonLat{180., 10.}, PointLonLat{0., 90.}, PointLonLat{1., -90.}}) {
        auto a2 = PointLonLat::make(std::get<PointLonLat>(a1).lon() + 720., std::get<PointLonLat>(a1).lat());
        EXPECT(points_equal(a1, a2));
    }

    PointXY p2{1., 2.};
    PointXYZ p3{1., 2., 3.};
    PointLonLat pll{4., 5.};

    for (const auto& ab : std::vector<std::pair<Point, Point>>{{p2, p2}, {p3, p3}, {pll, pll}}) {
        EXPECT(points_equal(ab.first, ab.second));
    }

    for (const auto& ab :
         std::vector<std::pair<Point, Point>>{{p2, p3}, {p2, pll}, {p3, p2}, {p3, pll}, {pll, p2}, {pll, p3}}) {
        EXPECT_THROWS_AS(points_equal(ab.first, ab.second), AssertionFailed);
    }
}


CASE("point_coordinates") {
    using names = std::vector<std::string>;

    EXPECT((point_coordinates<PointXY>() == names{"x", "y"}));
    EXPECT((point_coordinates<PointXYZ>() == names{"x", "y", "z"}));
    EXPECT((point_coordinates<PointLonLat>() == names{"longitude", "latitude"}));
    EXPECT((point_coordinates<PointLonLatR>() == names{"longitude_r", "latitude_r"}));
    EXPECT((point_coordinates<PointLonLatH>() == names{"longitude", "latitude", "height"}));

    // one name per coordinate
    EXPECT(point_coordinates<PointXY>().size() == PointXY::DIMS);
    EXPECT(point_coordinates<PointXYZ>().size() == PointXYZ::DIMS);
    EXPECT(point_coordinates<PointLonLat>().size() == PointLonLat::DIMS);
    EXPECT(point_coordinates<PointLonLatR>().size() == PointLonLatR::DIMS);
    EXPECT(point_coordinates<PointLonLatH>().size() == PointLonLatH::DIMS);

    // as the point type, the same names
    EXPECT(&point_coordinates(Point{PointXY{1., 2.}}) == &point_coordinates<PointXY>());
    EXPECT(&point_coordinates(Point{PointXYZ{1., 2., 3.}}) == &point_coordinates<PointXYZ>());
    EXPECT(&point_coordinates(Point{PointLonLat{4., 5.}}) == &point_coordinates<PointLonLat>());
    EXPECT(&point_coordinates(Point{PointLonLatR{4., 5.}}) == &point_coordinates<PointLonLatR>());
    EXPECT(&point_coordinates(Point{PointLonLatH{4., 5., 6.}}) == &point_coordinates<PointLonLatH>());

    EXPECT_THROWS_AS(point_coordinates(Point{}), BadValue);

    // by the Point alternative index (not the empty point)
    const std::vector<Point> points{Point{PointXY{}}, Point{PointXYZ{}}, Point{PointLonLat{}}, Point{PointLonLatR{}},
                                    Point{PointLonLatH{}}};
    for (const auto& p : points) {
        EXPECT(&point_coordinates(p.index()) == &point_coordinates(p));
    }

    EXPECT_THROWS_AS(point_coordinates(Point{}.index()), BadValue);
    EXPECT_THROWS_AS(point_coordinates(std::variant_size_v<Point>), BadValue);
}


CASE("empty points") {
    const Point empty;
    EXPECT(std::holds_alternative<std::monostate>(empty));

    EXPECT(points_equal(empty, Point{}));
    EXPECT(points_equal(empty, Point{}, 1.));
    EXPECT_THROWS_AS(points_equal(empty, Point{PointXY{1., 2.}}), AssertionFailed);

    std::ostringstream out;
    out << empty;
    EXPECT(out.str() == "{}");
}

}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
