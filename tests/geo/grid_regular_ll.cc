// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/Projection.h"
#include "eckit/geo/Range.h"
#include "eckit/geo/area/BoundingBox.h"
#include "eckit/geo/grid/regular/RegularLL.h"
#include "eckit/geo/order/RegularScan.h"
#include "eckit/geo/projection/Rotation.h"
#include "eckit/spec/Custom.h"
#include "eckit/testing/Test.h"


namespace eckit::geo::test {


using grid::regular::RegularLL;


CASE("RegularLL::Increments: periodic, shifted") {
    using Increments = grid::regular::RegularLL::Increments;

    // longitudes around the globe, of an increment dividing it exactly
    EXPECT(Increments(1., 1.).periodic());
    EXPECT(Increments(0.25, 0.25).periodic());
    EXPECT(Increments(45. / 128., 30. / 128.).periodic());
    EXPECT(Increments(1. / 120., 1. / 120.).periodic());  // as a double (0.008333...)
    EXPECT_NOT(Increments(0.7, 0.7).periodic());
    EXPECT_NOT(Increments(0., 1.).periodic());

    // points off the multiples of the increments, of each increment (zero not shifting)
    const Increments inc(1., 0.5);
    EXPECT_NOT(inc.shifted(PointLonLat{2., -1.5}));
    EXPECT(inc.shifted(PointLonLat{0.5, 0.}));
    EXPECT(inc.shifted(PointLonLat{0., 0.25}));
    EXPECT(inc.lon_shifted(0.5) && !inc.lat_shifted(0.5));

    const Increments half(45. / 128., 30. / 128.);  // MIR-351
    EXPECT(half.shifted(PointLonLat{45. / 256., 0.}));
    EXPECT(half.shifted(PointLonLat{0., 15. / 128.}));
    EXPECT_NOT(half.shifted(PointLonLat{45. / 128., -30. / 128.}));

    EXPECT_NOT(Increments(0., 0.).shifted(PointLonLat{0.5, 0.5}));
}


CASE("rotated: spec equivalences") {
    auto grd = [](const std::string& str) { return std::unique_ptr<const Grid>(GridFactory::make_from_string(str)); };

    for (const auto* spec : {
             R"({"grid":[5,5],"rotation":[-40,-20]})",
             R"({"grid":[5,5],"projection":{"south_pole":[-20,-40],"type":"rotation"}})",
             R"({"grid":[5,5],"projection":{"south_pole_lon":-20,"south_pole_lat":-40,"type":"rotation"}})",
             R"({"grid":[5,5],"projection":{"rotation":[-40,-20],"type":"rotation"}})",
         }) {
        EXPECT(grd(spec)->spec_str() == R"({"grid":[5,5],"projection":{"south_pole":[-20,-40],"type":"rotation"}})");
    }

    for (const auto* spec : {
             R"({"grid":[5,5]})",
             R"({"grid":[5,5],"rotation":[-90,0]})",
             R"({"grid":[5,5],"projection":{"south_pole":[0,-90],"type":"rotation"}})",
             R"({"grid":[5,5],"projection":{"south_pole_lon":0,"south_pole_lat":-90,"type":"rotation"}})",
         }) {
        EXPECT(grd(spec)->spec_str() == R"({"grid":[5,5]})");
        EXPECT(grd(spec)->projection().type() == "eqc");  // not a rotation
    }

    struct {
        std::string a;
        std::string b;
        std::string c;
    } tests[]{
        {R"({"grid":[5,5],"rotation":[-90,-20]})",                                   //
         R"({"grid":[5,5],"projection":{"type":"rotation","south_pole_lon":-20}})",  //
         R"({"grid":[5,5],"projection":{"type":"rotation","south_pole":[-20,-90]}})"},

        {R"({"grid":[5,5],"rotation":[-90,0]})",  //
         R"({"grid":[5,5]})",                     //
         R"({"grid":[5,5],"projection":{"type":"rotation","south_pole_lon":-720}})"},
    };

    for (const auto& test : tests) {
        EXPECT(grd(test.a)->spec_str() == grd(test.b)->spec_str());
        EXPECT(grd(test.b)->spec_str() == grd(test.c)->spec_str());
    }
}


CASE("rotated") {
    const PointLonLat south_pole{-20., -40.};
    const projection::Rotation rotation(south_pole);

    std::unique_ptr<const Grid> grid(
        GridFactory::make_from_string("{area: [10, -10, -10, 10], grid: [5, 5], rotation: [-40, -20]}"));


    SECTION("spec") {
        // the 'rotation' shorthand canonicalises to a projection, and 'area' stays in the rotated frame
        EXPECT(grid->spec_str() ==
               R"({"area":[10,-10,-10,10],"grid":[5,5],"projection":{"south_pole":[-20,-40],"type":"rotation"}})");

        std::unique_ptr<const Grid> same(GridFactory::make_from_string(grid->spec_str()));
        EXPECT(*grid == *same);

        std::unique_ptr<const Grid> unrotated(
            GridFactory::make_from_string("{area: [10, -10, -10, 10], grid: [5, 5]}"));
        EXPECT(grid->size() == unrotated->size());
        EXPECT(*grid != *unrotated);
    }


    SECTION("x and y (rotated frame)") {
        const auto& x = grid->x().values();
        const auto& y = grid->y().values();
        EXPECT(points_equal(PointLonLat{x.front(), y.front()}, PointLonLat{-10., 10.}));
        EXPECT(points_equal(PointLonLat{x.back(), y.back()}, PointLonLat{10., -10.}));
    }


    SECTION("points are rotated") {
        std::unique_ptr<const Grid> unrotated(
            GridFactory::make_from_string("{area: [10, -10, -10, 10], grid: [5, 5]}"));

        auto points = grid->to_points();
        auto before = unrotated->to_points();
        ASSERT(points.size() == before.size());

        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(points[i], rotation.inv(std::get<PointLonLat>(before[i]))));
        }

        // the south pole of the rotated sphere is where (0, -90) lands
        EXPECT(points_equal(rotation.inv(SOUTH_POLE), south_pole));
    }


    SECTION("bounding box") {
        const auto& bbox = grid->boundingBox();

        // the geographic envelope, not the rotated frame's [10, -10, -10, 10]
        auto expected =
            area::BoundingBox::make_from_projection(PointLonLat{-10., -10.}, PointLonLat{10., 10.}, rotation);
        ASSERT(expected);

        EXPECT(bbox == *expected);

        for (const auto& p : grid->to_points()) {
            auto q = std::get<PointLonLat>(p);
            EXPECT(bbox.contains(q));
        }
    }


    SECTION("compare") {
        constexpr double EPS = 1e-6;
        const std::vector<PointLonLat> points_ref{
            {-30.37923437901262, 54.30167983367708}, {-30.21461696695217, 54.28605285392668},
            {-30.05013625049183, 54.27016346802356}, {-29.88579431820473, 54.25401202651201},
            {-29.72159324673793, 54.23759888507955}, {-29.55753510066738, 54.22092440451927},
            {-29.39362193235515, 54.20398895069178}, {-29.22985578180936, 54.18679289448672},
            {-29.06623867654653, 54.16933661178392}, {-28.90277263145643, 54.15162048341411},
        };

        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(
            R"({area:[26.65, 5.75, -13.25, 30.45], grid:[0.1, 0.1], order:i+j+, rotation:[-22, 320]})"));
        ASSERT(grid);

        EXPECT(grid->projection().type() == "rotation");
        EXPECT(grid->size() >= points_ref.size());

        auto points = grid->to_points();
        for (size_t i = 0; i < points_ref.size(); ++i) {
            EXPECT(points_equal(points[i], points_ref[i], EPS));
        }
    }


    SECTION("global, and the area and rotation of other longitudes (as normalised on encoding)") {
        auto grd = [](const std::string& str) {
            return std::unique_ptr<const Grid>(GridFactory::make_from_string(str));
        };

        auto global = grd("{grid: [10, 10], rotation: [-43, 10]}");
        EXPECT(global->spec_str() == R"({"grid":[10,10],"projection":{"south_pole":[10,-43],"type":"rotation"}})");
        EXPECT(global->x().size() == 36);
        EXPECT(global->y().size() == 19);

        // the same points, whichever the longitudes of the area (the rotated frame's) and of the south pole are
        auto a = grd("{area: [10, -10, -10, 10], grid: [1, 1], rotation: [-43, 10]}");
        EXPECT(a->size() == 21 * 21);

        const auto pa = a->to_points();
        const std::vector<std::string> specs{"{area: [10, 350, -10, 370], grid: [1, 1], rotation: [-43, 10]}",
                                             "{area: [10, -10, -10, 10], grid: [1, 1], rotation: [-43, 370]}",
                                             "{area: [10, 350, -10, 370], grid: [1, 1], rotation: [-43, -350]}"};
        for (const auto& spec : specs) {
            const auto pb = grd(spec)->to_points();
            EXPECT(pb.size() == pa.size());
            for (size_t i = 0; i < pa.size(); ++i) {
                EXPECT(points_equal(std::get<PointLonLat>(pa[i]), std::get<PointLonLat>(pb[i])));
            }
        }
    }
}


CASE("global, non-shifted") {
    std::unique_ptr<Grid> a(new RegularLL(spec::Custom{{{"grid", std::vector<double>{90, 90}}}}));

    EXPECT(a->size() == 4 * 3);

    std::vector<PointLonLat> ref{{0., 90.},  {90., 90.},  {180., 90.},  {270., 90.},  //
                                 {0., 0.},   {90., 0.},   {180., 0.},   {270., 0.},   //
                                 {0., -90.}, {90., -90.}, {180., -90.}, {270., -90.}};

    EXPECT(points_equal(a->first_point(), ref.front()));
    EXPECT(points_equal(a->last_point(), ref.back()));

    const auto points = a->to_points();

    ASSERT(points.size() == ref.size());
    EXPECT(points.size() == a->size());

    auto q = ref.cbegin();
    for (const auto& p : points) {
        EXPECT(points_equal(p, *q++));
    }

    RegularLL b(spec::Custom{{{"grid", std::vector<double>{1, 1}}}});

    EXPECT(b.size() == 360 * 181);
    EXPECT(b.spec_str() == R"({"grid":[1,1]})");

    for (const double d : {
             7.,
             0.35,
             0.7,
             0.8,
             1.4,
             1.6,
         }) {
        const auto spec_ref = RegularLL({d, d}).spec_str();

        std::unique_ptr<const Grid> grid1(GridFactory::build(spec::Custom{{{"grid", std::vector<double>{d, d}}}}));

        EXPECT(grid1->spec_str() == spec_ref);

        std::unique_ptr<const Grid> grid2(GridFactory::make_from_string(std::to_string(d) + "/" + std::to_string(d)));

        EXPECT(grid2->spec_str() == spec_ref);
    }
}


CASE("global, shifted") {
    SECTION("shifted reference, 1/1") {
        for (const auto& grid : {
                 RegularLL({1., 1.}, {89.5, 0., -89.5, 360.}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {89.5, 0., -89.5, 359.5}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {89.5, 0.5, -89.5, 359.5}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {90., 0.5, -90., 360.}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {89.5, 0.5, -90., 360.5}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {90., 0.5, -89.5, 361.}, {0.5, 0.5}),
                 RegularLL({1., 1.}, {}, {0.5, 0.5}),
             }) {
            static const std::string spec_ref = R"({"grid":[1,1],"reference":[0.5,0.5]})";

            EXPECT(grid.nx() == 360);
            EXPECT(grid.ny() == 180);
            EXPECT(grid.size() == 360 * 180);
            EXPECT(grid.spec_str() == spec_ref);
        }
    }


    SECTION("shifted reference, 12/1") {
        for (const auto& grid : {
                 RegularLL({2., 1.}, {89.5, 0., -89.5, 360.}, {1., 0.5}),
                 RegularLL({2., 1.}, {89.5, 0., -89.5, 359.5}, {1., 0.5}),
                 RegularLL({2., 1.}, {89.5, 1., -89.5, 359.5}, {1., 0.5}),
                 RegularLL({2., 1.}, {90., 1., -90., 360.}, {1., 0.5}),
                 RegularLL({2., 1.}, {89.5, 1., -90., 360.5}, {1., 0.5}),
                 RegularLL({2., 1.}, {90., 1., -89.5, 361.}, {1., 0.5}),
                 RegularLL({2., 1.}, {}, {1., 0.5}),
             }) {
            static const std::string spec_ref = R"({"grid":[2,1],"reference":[1,0.5]})";

            EXPECT(grid.nx() == 180);
            EXPECT(grid.ny() == 180);
            EXPECT(grid.size() == 180 * 180);
            EXPECT(grid.spec_str() == spec_ref);
        }
    }


    SECTION("round-trip through spec (small)") {
        PointLonLat reference{45., 45.};
        RegularLL grid({90, 90}, {}, reference);

        std::vector<size_t> shape{2, 4};
        EXPECT(grid.shape() == shape);
        EXPECT(points_equal(grid.first_point(), reference));

        const Grid& grid_ref = grid;
        std::unique_ptr<const Grid> reconstructed(GridFactory::build(grid_ref.spec()));

        EXPECT(*reconstructed == grid);
    }


    SECTION("round-trip through spec (N96-like)") {
        PointLonLat reference{0.9375, 89.375};
        RegularLL grid({1.875, 1.25}, {}, reference);

        std::vector<size_t> shape{144, 192};
        EXPECT(grid.shape() == shape);
        EXPECT(points_equal(grid.first_point(), reference));

        const Grid& grid_ref = grid;
        std::unique_ptr<const Grid> reconstructed(GridFactory::build(grid_ref.spec()));

        EXPECT(*reconstructed == grid);
    }
}


CASE("non-global, non-shifted") {
    /*
     *  1
     *  0  .  .  .  .
     * -1
     *    -1  0  1  2
     */

    RegularLL grid({1, 2}, {1, -1, -1, 2});

    const std::vector<PointLonLat> ref{{-1., 0.}, {0., 0.}, {1., 0.}, {2., 0.}};

    auto points = grid.to_points();
    ASSERT(points.size() == ref.size());

    EXPECT(points.size() == grid.size());

    auto it = grid.begin();
    for (size_t i = 0; i < points.size(); ++i) {
        EXPECT(points_equal(ref[i], points[i]));
        EXPECT(points_equal(ref[i], *it));
        ++it;
    }
    EXPECT(it == grid.end());

    size_t i = 0;
    for (const auto& it : grid) {
        EXPECT(points_equal(ref[i++], it));
    }
    EXPECT(i == grid.size());
}


CASE("non-global, shifted") {
    SECTION("shifted #1") {
        RegularLL b(spec::Custom{{{"grid", std::vector<double>{2, 1}}, {"area", std::vector<double>{10, 1, 1, 10}}}});

        EXPECT(b.size() == 5 * 10);
        EXPECT(b.spec_str() == R"({"area":[10,1,1,9],"grid":[2,1],"reference":[1,0]})");
    }


    SECTION("shifted #2") {
        /*
         *  1
         *  0  .  .  .  .
         * -1
         *    -1  0  1  2
         */

        RegularLL grid({1, 2}, {1, -1, -1, 2}, {-1, -1});

        const std::vector<PointLonLat> ref{
            {-1., 1.}, {0., 1.}, {1., 1.}, {2., 1.}, {-1., -1.}, {0., -1.}, {1., -1.}, {2., -1.},
        };

        auto points = grid.to_points();
        ASSERT(points.size() == ref.size());

        EXPECT(points.size() == grid.size());

        auto it = grid.begin();
        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(ref[i], points[i]));
            EXPECT(points_equal(ref[i], *it));
            ++it;
        }
        EXPECT(it == grid.end());

        size_t i = 0;
        for (const auto& it : grid) {
            EXPECT(points_equal(ref[i++], it));
        }
        EXPECT(i == grid.size());
    }
}


CASE("MARS-like grid + area -> gridSpec-like grid + area + reference") {
    enum Arrangement {
        T,  // Arakawa C-grid T points (center)
        U,  // Arakawa C-grid U points (west-east faces)
        V,  // Arakawa C-grid V points (south-north faces)
    };

    struct test {
        double inc;
        Arrangement arrangement;
        std::string expected_spec_str;
    };

    for (
        const auto& [inc, arr, expected_spec_str] : {
            test{1., T,  //
                 R"({"area":[90,-179.5,-90,180.5],"grid":[1,1],"reference":[0.5,0.5]})"},
            test{1., U,  //
                 R"({"area":[90,-180,-90,180],"grid":[1,1],"reference":[0,0.5]})"},
            test{1., V,  //
                 R"({"area":[90,-179.5,-90,180.5],"grid":[1,1],"reference":[0.5,0]})"},
            test{0.25, T,  //
                 R"({"area":[90,-179.875,-90,180.125],"grid":[0.25,0.25],"reference":[0.125,0.125]})"},
            test{0.25, U,  //
                 R"({"area":[90,-180,-90,180],"grid":[0.25,0.25],"reference":[0,0.125]})"},
            test{0.25, V,  //
                 R"({"area":[90,-179.875,-90,180.125],"grid":[0.25,0.25],"reference":[0.125,0]})"},
            test{0.1, T,  //
                 R"({"area":[90,-179.95,-90,180.05],"grid":[0.1,0.1],"reference":[0.05,0.05]})"},
            test{0.1, U,  //
                 R"({"area":[90,-180,-90,180],"grid":[0.1,0.1],"reference":[0,0.05]})"},
            test{0.1, V,  //
                 R"({"area":[90,-179.95,-90,180.05],"grid":[0.1,0.1],"reference":[0.05,0]})"},
            test{
                1. / 12., T,  //
                R"({"area":[90,-179.958333333333,-90,180.041666666667],"grid":[0.0833333333333333,0.0833333333333333],"reference":[0.0416666666666667,0.0416666666666667]})"},
            test{
                1. / 12., U,  //
                R"({"area":[90,-180,-90,180],"grid":[0.0833333333333333,0.0833333333333333],"reference":[0,0.0416666666666667]})"},
            test{
                1. / 12., V,  //
                R"({"area":[90,-179.958333333333,-90,180.041666666667],"grid":[0.0833333333333333,0.0833333333333333],"reference":[0.0416666666666667,0]})"},
            test{0.05, T,  //
                 R"({"area":[90,-179.975,-90,180.025],"grid":[0.05,0.05],"reference":[0.025,0.025]})"},
            test{0.05, U,  //
                 R"({"area":[90,-180,-90,180],"grid":[0.05,0.05],"reference":[0,0.025]})"},
            test{0.05, V,  //
                 R"({"area":[90,-179.975,-90,180.025],"grid":[0.05,0.05],"reference":[0.025,0]})"},
            test{
                1. / 60., T,  //
                R"({"area":[90,-179.991666666667,-90,180.008333333333],"grid":[0.0166666666666667,0.0166666666666667],"reference":[0.00833333333333333,0.00833333333333333]})"},
            test{
                1. / 60., U,  //
                R"({"area":[90,-180,-90,180],"grid":[0.0166666666666667,0.0166666666666667],"reference":[0,0.00833333333333333]})"},
            test{
                1. / 60., V,  //
                R"({"area":[90,-179.991666666667,-90,180.008333333333],"grid":[0.0166666666666667,0.0166666666666667],"reference":[0.00833333333333333,0]})"},
        }) {
        auto n = static_cast<size_t>(90. / inc);
        std::vector<size_t> expected_shape{2 * n + (arr == V ? 1 : 0), 4 * n};

        std::vector<double> grid = {inc, inc};
        std::vector<double> area = {90 - (arr == V ? 0 : inc / 2), -180 + (arr == U ? 0 : inc / 2),
                                    -90 + (arr == V ? 0 : inc / 2), 180 - (arr == U ? 0 : inc / 2)};
        spec::Custom spec{{"grid", grid}, {"area", area}};

        RegularLL g1({grid[0], grid[1]}, {area[0], area[1], area[2], area[3]}, {area[1], area[2]});
        EXPECT(expected_shape == g1.shape());
        EXPECT(g1.spec_str() == expected_spec_str);

        RegularLL g2(spec);
        EXPECT(g1 == g2);

        std::unique_ptr<const Grid> g3(GridFactory::build(spec));
        ASSERT(g3);
        EXPECT(g1 == *g3);

        std::unique_ptr<const Grid> g4(GridFactory::make_from_string(spec.str()));
        ASSERT(g4);
        EXPECT(g1 == *g4);
    }
}


CASE("scan modes") {
    SECTION("i+j- (default)") {
        // i increasing (west to east), j decreasing (North to South)
        RegularLL grid({90., 90.});

        EXPECT(grid.order() == "i+j-");
        EXPECT(grid.size() == 4 * 3);
        EXPECT(grid.spec_str() == R"({"grid":[90,90]})");

        const std::vector<PointLonLat> ref{
            {0., 90.},  {90., 90.},  {180., 90.},  {270., 90.},   //
            {0., 0.},   {90., 0.},   {180., 0.},   {270., 0.},    //
            {0., -90.}, {90., -90.}, {180., -90.}, {270., -90.},  //
        };

        auto points = grid.to_points();
        ASSERT(points.size() == ref.size());

        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(ref[i], points[i]));
        }
    }

    SECTION("i+j+") {
        // i increasing (west to east), j increasing (South to North)
        RegularLL grid({90., 90.}, {}, {}, order::RegularScan{"i+j+"});

        EXPECT(grid.order() == "i+j+");
        EXPECT(grid.size() == 4 * 3);
        EXPECT(grid.spec_str() == R"({"grid":[90,90],"order":"i+j+"})");

        const std::vector<PointLonLat> ref{
            {0., -90.}, {90., -90.}, {180., -90.}, {270., -90.},  //
            {0., 0.},   {90., 0.},   {180., 0.},   {270., 0.},    //
            {0., 90.},  {90., 90.},  {180., 90.},  {270., 90.},   //
        };

        auto points = grid.to_points();
        ASSERT(points.size() == ref.size());

        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(ref[i], points[i]));
        }
    }

    SECTION("j+i+") {
        RegularLL grid({1., 1.}, {1, 0, 0, 2}, {}, order::RegularScan{"j+i+"});

        EXPECT(grid.order() == "j+i+");
        EXPECT(grid.size() == 2 * 3);

        const std::vector<PointLonLat> ref{{0, 0}, {0, 1}, {1, 0}, {1, 1}, {2, 0}, {2, 1}};

        auto points = grid.to_points();
        ASSERT(points.size() == ref.size());

        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(ref[i], points[i]));
        }
    }
}


CASE("arakawa c-grids") {
    SECTION("properties") {
        struct test {
            size_t N;
            std::vector<size_t> shape;
            PointLonLat inc;
        };

        auto increments = [](const Grid& g) -> PointLonLat {
            auto grid = g.spec().get_double_vector("grid");
            ASSERT(grid.size() == 2);
            return {grid[0], grid[1]};
        };

        auto reference = [](const Grid& g) -> PointLonLat {
            auto ref = g.spec().get_double_vector("reference");
            ASSERT(ref.size() == 2);
            return {ref[0], ref[1]};
        };


        for (const auto& [N, shape, inc] : {
                 test{48, {72, 96}, {3.75, 2.5}},
                 test{96, {144, 192}, {1.875, 1.25}},
                 test{144, {216, 288}, {1.25, 0.833333333333333}},
                 test{216, {324, 432}, {0.833333333333333, 0.555555555555556}},
                 test{320, {480, 640}, {0.5625, 0.375}},
                 test{400, {600, 800}, {0.45, 0.3}},
                 test{512, {768, 1024}, {0.3515625, 0.234375}},
                 test{640, {960, 1280}, {0.28125, 0.1875}},
                 test{768, {1152, 1536}, {0.234375, 0.15625}},
                 test{1280, {1920, 2560}, {0.140625, 0.09375}},
             }) {
            spec::Custom spec({{"type", "arakawa_c_um"}, {"N", N}});
            PointLonLat ref{inc.lon() / 2., inc.lat() / 2.};

            std::unique_ptr<const Grid> g(GridFactory::build(spec));

            EXPECT(points_equal(increments(*g), inc));
            EXPECT(points_equal(reference(*g), ref));
            EXPECT(g->shape() == shape);

            spec.set("arrangement", "T");
            std::unique_ptr<const Grid> t(GridFactory::build(spec));

            EXPECT(points_equal(increments(*t), inc));
            EXPECT(points_equal(reference(*g), ref));
            EXPECT(t->shape() == shape);

            spec.set("arrangement", "U");
            std::unique_ptr<const Grid> u(GridFactory::build(spec));

            EXPECT(points_equal(increments(*u), inc));
            EXPECT(points_equal(reference(*g), ref));
            EXPECT(u->shape() == shape);

            spec.set("arrangement", "V");
            std::unique_ptr<const Grid> v(GridFactory::build(spec));

            EXPECT(points_equal(increments(*v), inc));
            EXPECT(points_equal(reference(*g), ref));

            auto test_shape_v = shape;
            test_shape_v[0] += 1;
            EXPECT(v->shape() == test_shape_v);
        }
    }


    SECTION("equality") {
        const std::vector<std::string> n96{
            "{type: arakawa_c_um, N: 96}",
            "{type: arakawa_c, N: 96, grid_factor: [2, 1.3333333333], order: i+j+}",
            "{grid: [1.875, 1.25], reference: [0.9375, 0.625], order: i+j+}",
            "{grid: [1.875, 1.25], area: [89.375, 0.9375, -89.375, 359.0625], order: i+j+}",
        };
        for (const auto& a : n96) {
            std::unique_ptr<const Grid> ga(GridFactory::make_from_string(a));

            for (const auto& b : n96) {
                std::unique_ptr<const Grid> gb(GridFactory::make_from_string(b));

                EXPECT(*ga == *gb);
            }
        }
    }


    SECTION("points") {
        spec::Custom spec({
            {"type", "arakawa_c_um"},
            {"N", 96},
        });

        std::vector<size_t> shape{144, 192};
        auto size = shape[0] * shape[1];

        constexpr PointLonLat::value_type EPS = 1e-3;

        spec.set("arrangement", "T");
        const auto points_t = std::unique_ptr<const Grid>(GridFactory::build(spec))->to_points();

        EXPECT(points_t.size() == size);

        EXPECT(points_equal(PointLonLat{0.9375, -89.375}, points_t.front()));
        EXPECT(points_equal(PointLonLat{2.8125, -89.375}, points_t[1]));
        EXPECT(points_equal(PointLonLat{357.188, 89.375}, points_t[size - 2], EPS));
        EXPECT(points_equal(PointLonLat{359.062, 89.375}, points_t.back(), EPS));

        spec.set("arrangement", "U");
        const auto points_u = std::unique_ptr<const Grid>(GridFactory::build(spec))->to_points();
        EXPECT(points_u.size() == size);

        EXPECT(points_equal(PointLonLat{0., -89.375}, points_u.front()));
        EXPECT(points_equal(PointLonLat{1.875, -89.375}, points_u[1]));
        EXPECT(points_equal(PointLonLat{356.25, 89.375}, points_u[size - 2], EPS));
        EXPECT(points_equal(PointLonLat{358.125, 89.375}, points_u.back(), EPS));

        spec.set("arrangement", "V");
        const auto points_v = std::unique_ptr<const Grid>(GridFactory::build(spec))->to_points();

        size = (shape[0] + 1) * shape[1];
        EXPECT(points_v.size() == size);

        EXPECT(points_equal(PointLonLat{0.9375, -90.}, points_v.front()));
        EXPECT(points_equal(PointLonLat{2.8125, -90.}, points_v[1]));
        EXPECT(points_equal(PointLonLat{357.188, 90.}, points_v[size - 2], EPS));
        EXPECT(points_equal(PointLonLat{359.062, 90.}, points_v.back(), EPS));
    }
}


CASE("scanning orders: same points and bounding box") {
    const std::vector<std::string> orders{"i+j+", "i-j-", "i-j+", "j-i+", "j+i+", "j-i-", "j+i-"};

    const std::vector<std::string> specs{
        "grid: [90, 90]",
        "grid: [10, 10]",
        "grid: [7, 7]",
        "grid: [10, 10], reference: [5, 5]",
        "grid: [10, 10], area: [60, -10, 30, 40]",
        "grid: [10, 10], area: [60, 350, 30, 400]",
        "grid: [10, 10], area: [60, -10, 30, 40], reference: [5, 5]",
        "grid: [3, 3], area: [10, -7, -10, 7]",
        "grid: [2, 2], area: [2, -4, -2, 4], rotation: [-40, 20]",
    };
    for (const std::string& spec : specs) {
        const std::unique_ptr<const Grid> canonical(GridFactory::make_from_string("{" + spec + "}"));
        const auto canonical_points = canonical->to_points();

        for (const auto& order : orders) {
            std::unique_ptr<const Grid> grid(GridFactory::make_from_string("{" + spec + ", order: " + order + "}"));

            EXPECT(grid->size() == canonical->size());
            EXPECT(grid->boundingBox() == canonical->boundingBox());

            const auto ren    = grid->reorder(canonical->order());
            const auto points = grid->to_points();
            for (size_t k = 0; k < points.size(); ++k) {
                EXPECT(points_equal(points[k], canonical_points[ren[k]]));
            }
        }
    }

    SECTION("first point") {
        for (const auto& [order, first] : std::vector<std::pair<std::string, PointLonLat>>{
                 {"i+j-", {0., 90.}},
                 {"i+j+", {0., -90.}},
                 {"i-j-", {270., 90.}},
                 {"i-j+", {270., -90.}},
                 {"j-i+", {0., 90.}},
                 {"j+i+", {0., -90.}},
                 {"j-i-", {270., 90.}},
                 {"j+i-", {270., -90.}},
             }) {
            std::unique_ptr<const Grid> grid(GridFactory::make_from_string("{grid: [90, 90], order: " + order + "}"));

            const auto [lats, lons] = grid->to_latlons();
            EXPECT(points_equal(PointLonLat{lons.front(), lats.front()}, first));
        }
    }
}


CASE("alternating rows (or columns)") {
    // rows (or columns) scanning in alternate directions, as GRIB alternativeRowScanning
    struct test_t {
        std::string order;
        std::vector<PointLonLat> expected;
    };

    for (const auto& test : std::vector<test_t>{
             {"i+-j-",
              {{0, 60},
               {1, 60},
               {2, 60},
               {3, 60},
               {3, 59},
               {2, 59},
               {1, 59},
               {0, 59},
               {0, 58},
               {1, 58},
               {2, 58},
               {3, 58}}},
             {"i-+j+",
              {{3, 58},
               {2, 58},
               {1, 58},
               {0, 58},
               {0, 59},
               {1, 59},
               {2, 59},
               {3, 59},
               {3, 60},
               {2, 60},
               {1, 60},
               {0, 60}}},
             {"j-+i+",
              {{0, 60},
               {0, 59},
               {0, 58},
               {1, 58},
               {1, 59},
               {1, 60},
               {2, 60},
               {2, 59},
               {2, 58},
               {3, 58},
               {3, 59},
               {3, 60}}},
         }) {
        std::unique_ptr<const Grid> grid(
            GridFactory::make_from_string("{grid: [1, 1], area: [60, 0, 58, 3], order: " + test.order + "}"));

        EXPECT(grid->order() == test.order);
        EXPECT(grid->spec_str() == R"({"area":[60,0,58,3],"grid":[1,1],"order":")" + test.order + R"("})");

        const auto points = grid->to_points();
        EXPECT(points.size() == test.expected.size());
        for (size_t k = 0; k < points.size(); ++k) {
            EXPECT(points_equal(points[k], test.expected[k]));
        }

        // reordered, as the grid of the default order
        std::unique_ptr<const Grid> plain(GridFactory::make_from_string("{grid: [1, 1], area: [60, 0, 58, 3]}"));
        const auto plain_points = plain->to_points();

        const auto ren = grid->reorder(plain->order());
        for (size_t k = 0; k < points.size(); ++k) {
            EXPECT(points_equal(points[k], plain_points[ren[k]]));
        }
    }
}


CASE("single point, row or column") {
    // the points as given, of the increment given (even in the direction of a single point), a single row or column its
    // own reference (so its spec gives the same, e.g. at 89.7 not on the multiples of 1)
    struct test_t {
        std::string spec;
        std::vector<size_t> shape;
        std::string spec_str;
        PointLonLat first;
        PointLonLat last;
    };

    for (const auto& test : std::vector<test_t>{
             {"{grid: [0.5, 0.5], area: [45, 10, 45, 10]}",
              {1, 1},
              R"({"area":[45,10,45,10],"grid":[0.5,0.5]})",
              {10., 45.},
              {10., 45.}},
             {"{grid: [0.5, 0.5], area: [45, 10, 45, 11]}",
              {1, 3},
              R"({"area":[45,10,45,11],"grid":[0.5,0.5]})",
              {10., 45.},
              {11., 45.}},
             {"{grid: [0.5, 0.5], area: [46, 10, 45, 10]}",
              {3, 1},
              R"({"area":[46,10,45,10],"grid":[0.5,0.5]})",
              {10., 46.},
              {10., 45.}},
             {"{grid: [0, 0], area: [45, 10, 45, 10]}",
              {1, 1},
              R"({"area":[45,10,45,10],"grid":[0,0]})",
              {10., 45.},
              {10., 45.}},
             {"{grid: [1, 1], area: [89.7, 10.2, 89.7, 11.2]}",
              {1, 2},
              R"({"area":[90,10.2,89.7,11.2],"grid":[1,1],"reference":[0.2,0.7]})",
              {10.2, 89.7},
              {11.2, 89.7}},
         }) {
        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(test.spec));

        EXPECT(grid->shape() == test.shape);
        EXPECT(grid->size() == test.shape[0] * test.shape[1]);
        EXPECT(grid->spec_str() == test.spec_str);
        EXPECT(points_equal(grid->first_point(), test.first));
        EXPECT(points_equal(grid->last_point(), test.last));

        const auto points = grid->to_points();
        EXPECT(points.size() == grid->size());
        EXPECT(points_equal(points.front(), test.first));
        EXPECT(points_equal(points.back(), test.last));

        std::unique_ptr<const Grid> same(GridFactory::make_from_string(grid->spec_str()));
        EXPECT(*same == *grid);
        EXPECT(same->size() == grid->size());
    }


    SECTION("rotated") {
        std::unique_ptr<const Grid> grid(
            GridFactory::make_from_string("{grid: [0.5, 0.5], area: [1, 2, 1, 2], rotation: [-40, 10]}"));

        EXPECT(grid->size() == 1);
        EXPECT(grid->spec_str() ==
               R"({"area":[1,2,1,2],"grid":[0.5,0.5],"projection":{"south_pole":[10,-40],"type":"rotation"}})");

        const projection::Rotation rotation(PointLonLat{10., -40.});
        const auto p = std::get<PointLonLat>(grid->to_points().front());
        EXPECT(points_equal(p, rotation.inv(PointLonLat{2., 1.})));
        EXPECT(points_equal(p, PointLonLat{13.175624, 50.957540}, 1e-6));
    }
}


CASE("RegularLL: rotated, projection as PROJ") {
    if (!ProjectionFactory::has_type("proj")) {
        return;
    }

    // rotated_ll (GRIB2.tmpl, latitudeOfSouthernPole=-40, longitudeOfSouthernPole=10)
    const std::string spec =
        R"({"area":[60,0,0,30],"grid":[2,2],"projection":{"south_pole":[10,-40],"type":"rotation"}})";
    const std::string spec_as_proj =
        R"({"area":[60,0,0,30],"grid":[2,2],"projection":{)"
        R"("source":"+proj=longlat +R=6371229",)"
        R"("target":"+proj=ob_tran +lon_0=10 +o_lat_p=40 +o_proj=longlat +R=6371229","type":"proj"}})";

    std::unique_ptr<const Grid> rotated(GridFactory::make_from_string(spec));
    std::unique_ptr<const Grid> rotated_as_proj(GridFactory::make_from_string(spec_as_proj));
    EXPECT(rotated->spec_str() == spec);
    EXPECT(rotated_as_proj->spec_str() == spec_as_proj);

    // rebuilt from either spec, the same
    std::unique_ptr<const Grid> from_spec(GridFactory::make_from_string(rotated->spec_str()));
    std::unique_ptr<const Grid> from_spec_as_proj(GridFactory::make_from_string(rotated_as_proj->spec_str()));
    EXPECT(*from_spec == *rotated);
    EXPECT(*from_spec_as_proj == *rotated_as_proj);

    // the same points, by all (first and last as GRIB)
    const auto points = rotated->to_points();
    EXPECT(points_equal(points.front(), PointLonLat{190., 70.}, 1e-6));
    EXPECT(points_equal(points.back(), PointLonLat{51.93010519, 41.56076257}, 1e-6));

    for (const auto* grid : {rotated_as_proj.get(), from_spec.get(), from_spec_as_proj.get()}) {
        const auto other = grid->to_points();
        EXPECT(other.size() == points.size());
        for (size_t i = 0; i < points.size(); ++i) {
            EXPECT(points_equal(other[i], points[i], 1e-6));
        }
    }
}


CASE("first and last points") {
    const std::vector<std::string> specs{"{grid: [5, 5]}", "{grid: [5, 5], rotation: [-40, -20]}",
                                         "{grid: [5, 5], order: i+-j-}", "{grid: [5, 5], order: j-i+}"};
    for (const std::string& spec : specs) {
        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(spec));

        EXPECT(points_equal(grid->first_point(), grid->point(0)));
        EXPECT(points_equal(grid->first_point(), *grid->begin()));
        EXPECT(points_equal(grid->last_point(), grid->point(grid->size() - 1)));
        EXPECT(points_equal(grid->last_point(), grid->to_points().back()));
    }
}


CASE("spec round trip, near the poles") {
    // a pole is included if a value, or within an increment (not if at an increment, where a value would be)
    const std::vector<std::string> specs{
        "{grid: [1, 1], area: [89, 0, 0, 10]}",
        "{grid: [1, 1], area: [0, 0, -89, 10]}",
        "{grid: [1, 1], area: [90, 0, 0, 10]}",
        "{grid: [0.5, 0.5], area: [89.5, 0, -89.5, 10]}",
    };
    for (const std::string& spec : specs) {
        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(spec));
        std::unique_ptr<const Grid> same(GridFactory::make_from_string(grid->spec_str()));

        EXPECT(*same == *grid);
        EXPECT(same->spec_str() == grid->spec_str());
        EXPECT(same->size() == grid->size());
        EXPECT(points_equal(same->first_point(), grid->first_point()));
        EXPECT(points_equal(same->last_point(), grid->last_point()));
    }

    std::unique_ptr<const Grid> grid(GridFactory::make_from_string("{grid: [1, 1], area: [89, 0, 0, 10]}"));
    EXPECT(grid->boundingBox().north() == 89.);
    EXPECT(grid->spec_str() == R"({"area":[89,0,0,10],"grid":[1,1]})");
}


CASE("no points (in the area)") {
    // of a reference not of the area (by default, its south-west corner, so of a point)
    const std::vector<std::string> specs{
        "{grid: [1, 1], area: [10.8, 0, 10.2, 10], reference: [0, 0]}",
        "{grid: [1, 1], area: [10, 0.2, 0, 0.8], reference: [0, 0]}",
    };
    for (const std::string& spec : specs) {
        EXPECT_THROWS_AS(std::unique_ptr<const Grid>(GridFactory::make_from_string(spec)), exception::GridError);
    }
}

}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
