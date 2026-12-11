// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <fstream>
#include <memory>
#include <vector>

#include "eckit/cache/DiskCache.h"
#include "eckit/cache/Download.h"
#include "eckit/cache/Exceptions.h"
#include "eckit/eckit_config.h"
#include "eckit/filesystem/PathName.h"
#include "eckit/geo/Area.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/LibEcKitGeo.h"
#include "eckit/geo/Search.h"
#include "eckit/geo/grid/Unstructured.h"
#include "eckit/geo/search/KDTreeCache.h"
#include "eckit/geo/search/KDTreeMemory.h"
#include "eckit/testing/Test.h"

#include "cache_testing.h"


namespace eckit::geo::test {


// ECKIT_GEO_CACHING=0 and ECKIT_GEO_CACHE_PATH (writable) are set by the test environment
CASE("not caching: cache files found (also in writable paths), but never written (downloads are temporary)") {
    EXPECT_NOT(LibEcKitGeo::caching());

    const auto& paths = LibEcKitGeo::cacheRoots().paths();
    EXPECT(paths.size() == 1);

    const auto& root = paths.front();
    eckit::cache::DiskCache::remove(root);
    root.mkdir();

    EXPECT(LibEcKitGeo::cacheReadablePaths() == paths);
    EXPECT(LibEcKitGeo::cacheWritablePaths().empty());
    EXPECT_THROWS(LibEcKitGeo::cacheDir());

    std::unique_ptr<const Grid> o16(GridFactory::make_from_string("{grid: O16}"));
    provision(root, Search::uid(*o16), points_xyz(*o16));

    std::unique_ptr<const Grid> o8(GridFactory::make_from_string("{grid: O8}"));

    std::unique_ptr<const Area> area(AreaFactory::make_from_string("{area: [60, 0, 30, 30]}"));
    const Grid::renumber_type provisioned{0, 1, 2};
    provision(root, *o16, *area, provisioned);

    const PathName file = root / "file";
    std::ofstream(file.asString()) << "file";

    const auto files = listing(root);

    SECTION("search: provisioned, otherwise in memory") {
        EXPECT(dynamic_cast<const search::KDTreeCache*>(&o16->search().kdtree()) != nullptr);
        EXPECT(dynamic_cast<const search::KDTreeMemory*>(&o8->search().kdtree()) != nullptr);
    }

    SECTION("crop: provisioned, otherwise computed") {
        EXPECT(o16->crop(*area) == provisioned);
        EXPECT_NOT(o8->crop(*area).empty());
    }

    SECTION("coordinates: in memory only") {
        const grid::Unstructured unstructured(std::vector<double>{1., 2.}, std::vector<double>{3., 4.});
        EXPECT_NOT(coordinates_cached(unstructured));
    }

#if eckit_HAVE_CURL
    SECTION("downloads: to a temporary directory (once), not to the cache") {
        const eckit::cache::Download download(LibEcKitGeo::cacheRootsOfInputs("download"));

        const auto path = download.toCachedPath("file://" + file.asString());
        EXPECT(path.exists());
        EXPECT(path.asString().rfind(root.asString(), 0) != 0);

        std::string content;
        std::ifstream(path.asString()) >> content;
        EXPECT(content == "file");

        EXPECT(download.toCachedPath("file://" + file.asString()) == path);
    }
#endif

    SECTION("cache paths of downloads: never written") {
        const eckit::cache::Download download(LibEcKitGeo::cacheRoots("download"));
        EXPECT_THROWS_AS(download.toCachedPath("file://" + file.asString()), eckit::cache::CacheError);
    }

    EXPECT(listing(root) == files);

    eckit::cache::DiskCache::remove(root);
}


}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
