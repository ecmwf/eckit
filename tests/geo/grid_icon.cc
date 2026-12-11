// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <memory>
#include <string>
#include <vector>

#include "eckit/geo/Grid.h"
#include "eckit/geo/grid/unstructured/ICON.h"
#include "eckit/spec/Custom.h"
#include "eckit/spec/Spec.h"
#include "eckit/testing/Test.h"
#include "eckit/utils/StringTools.h"


namespace eckit::geo::test {


const std::string GRID   = "icon-grid-0055-r02b05-n";
const Grid::uid_type UID = "e234e01a8556e9a84bcb42361d2f24e0";
const std::vector<long> SHAPE{2656};


CASE("spec") {
    std::unique_ptr<spec::Spec> spec(GridFactory::make_spec(spec::Custom({{"uid", UID}})));

    EXPECT(spec->get_string("type") == "ICON");
    EXPECT(spec->get_string("name") == GRID);
    EXPECT(spec->get_string("icon_number_of_grid_used") == "55");
    EXPECT(spec->get_string("icon_type") == "hrz_regional");
    EXPECT(spec->get_string("arrangement") == "C");
    EXPECT(spec->get_string("uid") == UID);
    EXPECT(spec->get_long_vector("shape") == SHAPE);

    std::unique_ptr<const Grid> grid1(GridFactory::make_from_string("{uid:" + UID + "}"));

    EXPECT(grid1->size() == SHAPE[0]);
    EXPECT(grid1->uid() == UID);

    std::unique_ptr<const Grid> grid2(GridFactory::build(spec::Custom({{"uid", UID}})));
    std::unique_ptr<const Grid> grid3(GridFactory::build(spec::Custom({{"grid", GRID}})));
    grid::unstructured::ICON grid4(UID);

    EXPECT(*grid1 == *grid2);
    EXPECT(*grid1 == *grid3);
    EXPECT(*grid1 == grid4);

    // uids in any case
    grid::unstructured::ICON upper(StringTools::upper(UID));
    EXPECT(upper.uid() == UID);
    EXPECT(*grid1 == upper);

    std::unique_ptr<spec::Spec> upper_spec(grid::unstructured::ICON::spec(StringTools::upper(UID)));
    EXPECT(upper_spec->get_string("uid") == UID);
}


CASE("spec round trip") {
    // by name, its name (not with its arrangement, as the grid isn't known by it), by uid too
    const std::vector<std::string> specs{"{grid: " + GRID + "}", "{uid: " + UID + "}"};
    for (const auto& spec : specs) {
        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(spec));
        EXPECT(grid->spec_str() == R"({"grid":")" + GRID + R"("})");

        std::unique_ptr<const Grid> same(GridFactory::make_from_string(grid->spec_str()));
        EXPECT(*grid == *same);
    }
}


CASE("name") {
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom({{"grid", GRID}})));

    EXPECT(grid->name() == GRID);
    EXPECT(grid->arrangement() == "C");
}


CASE("type") {
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom({{"grid", GRID}})));

    EXPECT(grid->type() == "ICON");

    std::unique_ptr<const Grid> from_gridspec(GridFactory::make_from_string("{grid: icon-ch2}"));
    std::unique_ptr<const Grid> from_spec(GridFactory::make_from_string(from_gridspec->spec_str()));

    EXPECT(from_gridspec->type() == "ICON");
    EXPECT(*from_spec == *from_gridspec);
}


CASE("equals") {
    std::unique_ptr<const Grid> grid1(GridFactory::make_from_string("{uid:" + UID + "}"));
    std::unique_ptr<const Grid> grid2(GridFactory::build(spec::Custom({{"uid", UID}})));
    std::unique_ptr<const Grid> grid3(GridFactory::build(spec::Custom({{"grid", GRID}})));
    grid::unstructured::ICON grid4(UID);

    EXPECT(*grid1 == *grid2);
    EXPECT(*grid2 == *grid3);
    EXPECT(*grid3 == grid4);
    EXPECT(grid4 == *grid1);
}


CASE("first and last points") {
    std::unique_ptr<const Grid> grid(GridFactory::make_from_string("{uid:" + UID + "}"));

    EXPECT(points_equal(grid->first_point(), grid->point(0)));
    EXPECT(points_equal(grid->first_point(), *grid->begin()));
    EXPECT(points_equal(grid->last_point(), grid->point(grid->size() - 1)));
    EXPECT(points_equal(grid->last_point(), grid->to_points().back()));
}


}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
