// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "eckit/geo/Area.h"
#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/area/BoundingBox.h"
#include "eckit/geo/area/BoundingBoxXY.h"
#include "eckit/geo/projection/Rotation.h"
#include "eckit/spec/Custom.h"
#include "eckit/testing/Test.h"


namespace eckit::geo::test {


CASE("AreaFactory::make_from_string") {
    const area::BoundingBox expected_area;
    const std::string expected_spec = expected_area.spec_str();

    for (const auto& spec : std::vector<std::string>{
             "{}",
             "{north: 90, south: -90, west: 0, east: 360}",
             "{type: bounding_box}",
             "{north: 90}",
         }) {
        std::unique_ptr<const Area> area(geo::AreaFactory::make_from_string(spec));

        EXPECT(area->spec_str() == expected_spec);
        EXPECT(expected_area == *area);
    }

    std::unique_ptr<const Area> area1(
        geo::AreaFactory::make_from_string(R"({north: 90, west: 0, south: -90, east: 360})"));

    EXPECT(area1->spec_str() == expected_spec);

    std::unique_ptr<const Area> area2(
        geo::AreaFactory::make_from_string(R"({north: 10, west: 35641, south: 0, east: 15130})"));

    // west as given
    EXPECT(area2->spec_str() == R"({"area":[10,35641,0,35650]})");
}


CASE("Area: spec, and as part of a grid's") {
    struct test_t {
        std::string area;
        std::string spec;
        std::string grid_spec;
    };

    for (const auto& test : std::vector<test_t>{
             {"{}", R"({"area":[90,0,-90,360]})", "{}"},
             {"{area: [10, 1, 0, 10]}", R"({"area":[10,1,0,10]})", R"({"area":[10,1,0,10]})"},
             {"{type: bounding_box_xy, bounding_box_xy: [0, 0, 1, 1]}",
              R"({"bounding_box_xy":[0,0,1,1],"type":"bounding_box_xy"})",
              R"({"area":{"bounding_box_xy":[0,0,1,1],"type":"bounding_box_xy"}})"},
         }) {
        std::unique_ptr<const Area> area(AreaFactory::make_from_string(test.area));
        EXPECT(area->spec_str() == test.spec);

        spec::Custom grid_spec;
        area->fill_grid_spec(grid_spec);
        EXPECT(grid_spec.str() == test.grid_spec);
    }
}


CASE("global") {
    area::BoundingBox a;
    area::BoundingBox b(90, 0, -90, 360);
    EXPECT(a == b);
}


CASE("global, of a rotation") {
    // the sphere is the sphere, whichever the rotation (also about the rotated pole), and a regional box isn't global
    const std::vector<double> angles{0., 15., 90., -15., 180.};
    for (const auto& angle : angles) {
        const projection::Rotation rotation({30., -40.}, angle);

        auto global = area::BoundingBox::make_from_projection(PointLonLat{0., -90.}, PointLonLat{360., 90.}, rotation);
        ASSERT(global);
        EXPECT(global->global());

        auto regional =
            area::BoundingBox::make_from_projection(PointLonLat{-10., -10.}, PointLonLat{10., 10.}, rotation);
        ASSERT(regional);
        EXPECT(!regional->global());
    }
}


CASE("latitude (checks)") {
    EXPECT_THROWS_AS(area::BoundingBox(-90, 0, 90, 360), exception::AreaError);  // fails South<=North
    EXPECT_NO_THROW(area::BoundingBox(90, 0, 90, 360));
    EXPECT_NO_THROW(area::BoundingBox(-90, 0, -90, 360));
}


CASE("longitude (normalisation)") {
    for (double west : {-900, -720, -540, -360, -180, 0, 180, 360, 540, 720, 900}) {
        area::BoundingBox a(90, west, 90, west);

        EXPECT(a.west() == west);
        EXPECT(a.empty());

        area::BoundingBox b{90, west, -90, west - 1};
        auto c = area::BoundingBox::make_from_area(90, west + 42 * 360., -90, west - 42 * 360. - 1);
        ASSERT(c);

        EXPECT(c->east() == c->west() + 360 - 1);
        EXPECT(b == *c);
    }
}


CASE("longitude (periodic, spanning 2 pi or more, from any west)") {
    for (const auto& [w, e] : std::vector<std::pair<double, double>>{{-180, 180}, {-180, 360}, {0, 360}, {10, 1000}}) {
        area::BoundingBox a{90, w, -90, e};
        auto b = area::BoundingBox::make_from_area(90, w, -90, e);
        ASSERT(b);

        for (const auto& c : {a, *b}) {
            EXPECT(c.periodic());
            EXPECT(c.east() == c.west() + PointLonLat::FULL_ANGLE);
        }
        EXPECT(b->west() == PointLonLat::normalise_angle_to_minimum(w, -PointLonLat::FLAT_ANGLE));
    }
}


CASE("assignment") {
    area::BoundingBox a(10, 1, -10, 100);
    area::BoundingBox b(20, 2, -20, 200);

    EXPECT_NOT(a.north() == b.north());
    EXPECT(a != b);
    EXPECT(a.spec_str() != b.spec_str());  // (the spec is computed, and kept)

    b = a;

    EXPECT(a.north() == b.north());
    EXPECT(a == b);
    EXPECT(a.spec_str() == b.spec_str());  // (the spec is of the assigned)

    b = {30., b.west(), b.south(), b.east()};

    EXPECT(b.north() == 30);
    EXPECT(a.north() == 10);

    area::BoundingBox c(a);

    EXPECT(a.north() == c.north());
    EXPECT(a == c);

    c = {40., c.west(), c.south(), c.east()};

    EXPECT(c.north() == 40);
    EXPECT(a.north() == 10);

    auto d(std::move(a));

    EXPECT(d.north() == 10);

    d = {50., d.west(), d.south(), d.east()};

    EXPECT(d.north() == 50);
}


CASE("comparison") {
    area::BoundingBox a(10, 1, -10, 100);
    area::BoundingBox b(20, 2, -20, 200);

    EXPECT(!area::bounding_box_equal(a, b));

    for (const auto& c : {a, b}) {
        const area::BoundingBox d{c.north(), c.west() + 42 * PointLonLat::FULL_ANGLE, c.south(),
                                  c.east() + 41 * PointLonLat::FULL_ANGLE};
        EXPECT(area::bounding_box_equal(c, d));
    }

    // both periodic: the intersection is from this west (e.g. the area cropping a grid)
    const area::BoundingBox crop{90, -180, -90, 360};
    area::BoundingBox grid{90, 0, -90, 360};
    EXPECT(crop.intersects(grid));
    EXPECT(grid.west() == -180.);
    EXPECT(grid.east() == 180.);
}


CASE("properties") {
    area::BoundingBox a{10, 1, -10, 100};
    area::BoundingBox b{20, 2, -20, 200};

    auto c = area::BoundingBox::make_global_prime();
    ASSERT(c);

    auto d = area::BoundingBox::make_global_antiprime();
    ASSERT(d);

    area::BoundingBox e;

    for (const auto& bb : {a, b, *c, *d, e}) {
        EXPECT(!bb.empty());
        EXPECT(bb.contains(PointLonLat{10, 0}));
        EXPECT(bb.global() == bb.contains(PointLonLat{0, 0}));
        EXPECT(bb.global() == (bb.periodic() && bb.contains(NORTH_POLE) && bb.contains(SOUTH_POLE)));
    }
}


CASE("intersects") {
    area::BoundingBox a(10, 1, -10, 100);
    area::BoundingBox b(20, 2, -20, 200);

    EXPECT(!area::bounding_box_equal(a, b));

    for (const auto& c : {a, b}) {
        const area::BoundingBox d{c.north(), c.west() + 42 * PointLonLat::FULL_ANGLE, c.south(),
                                  c.east() + 41 * PointLonLat::FULL_ANGLE};
        EXPECT(area::bounding_box_equal(c, d));
    }

    // both periodic: the intersection is from this west (e.g. the area cropping a grid)
    const area::BoundingBox crop{90, -180, -90, 360};
    area::BoundingBox grid{90, 0, -90, 360};
    EXPECT(crop.intersects(grid));
    EXPECT(grid.west() == -180.);
    EXPECT(grid.east() == 180.);
}


CASE("BoundingBoxXY") {
    const area::BoundingBoxXY box(0, 0, 2, 1);

    // inside, including the edges, and outside
    const std::vector<PointXY> inside{PointXY{1, 0.5}, PointXY{0, 0}, PointXY{2, 1}, PointXY{0, 1}};
    for (const auto& p : inside) {
        EXPECT(box.contains(p));
    }

    const std::vector<PointXY> outside{PointXY{-1, 0.5}, PointXY{3, 0.5}, PointXY{1, -1}, PointXY{1, 2}};
    for (const auto& p : outside) {
        EXPECT_NOT(box.contains(p));
    }

    EXPECT(box.contains(area::BoundingBoxXY(0.5, 0.5, 1, 1)));
    EXPECT_NOT(box.contains(area::BoundingBoxXY(0.5, 0.5, 3, 1)));

    // of (x, y) points, not (lon, lat)
    EXPECT_THROWS_AS(box.contains(PointLonLat{1, 0.5}), exception::AreaError);

    // min <= max
    EXPECT_THROWS_AS(area::BoundingBoxXY(2, 0, 0, 1), exception::AreaError);

    // from a spec, as the four values
    using A = std::unique_ptr<const Area>;

    A from_spec(AreaFactory::make_from_string("{type: bounding_box_xy, bounding_box_xy: [0, 0, 2, 1]}"));
    EXPECT(from_spec->spec_str() == R"({"bounding_box_xy":[0,0,2,1],"type":"bounding_box_xy"})");

    const std::vector<std::string> specs{"{type: bounding_box_xy, bounding_box_xy: [0, 0, 2]}",
                                         "{type: bounding_box_xy, min_x: 0, min_y: 0, max_x: 2, max_y: 1}"};
    for (const std::string& spec : specs) {
        EXPECT_THROWS_AS(A(AreaFactory::make_from_string(spec)), exception::SpecError);
    }

    EXPECT_THROWS_AS(A(AreaFactory::make_from_string("{type: bounding_box_xy, bounding_box_xy: [2, 0, 0, 1]}")),
                     exception::AreaError);
}


}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
