// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <algorithm>
#include <cmath>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/Search.h"
#include "eckit/geo/figure/Sphere.h"
#include "eckit/geo/projection/LonLatToXYZ.h"
#include "eckit/geo/search/KDTreeCache.h"
#include "eckit/spec/Custom.h"
#include "eckit/testing/Test.h"


namespace eckit::geo::test {


using Neighbours = Search::Neighbours;


std::vector<size_t> indices(const Neighbours& neighbours) {
    std::vector<size_t> result;
    for (const auto& n : neighbours) {
        result.push_back(n.index);
    }
    return result;
}


bool approx(double a, double b, double eps = 1e-12) {
    return std::abs(a - b) <= eps;
}


// distance-sorted (then index) neighbours, by brute force
Neighbours brute_force(const std::vector<PointXYZ>& points, const PointXYZ& q) {
    Neighbours all;
    for (size_t i = 0; i < points.size(); ++i) {
        all.push_back({points[i], i, PointXYZ::distance(points[i], q)});
    }

    std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) {
        return a.distance < b.distance || (a.distance == b.distance && a.index < b.index);
    });
    return all;
}


Neighbours brute_force_knn(const std::vector<PointXYZ>& points, const PointXYZ& q, size_t k) {
    auto all = brute_force(points, q);
    all.resize(std::min(k, all.size()));
    return all;
}


Neighbours brute_force_radius(const std::vector<PointXYZ>& points, const PointXYZ& q, double radius) {
    auto all = brute_force(points, q);
    all.erase(std::remove_if(all.begin(), all.end(), [radius](const auto& n) { return n.distance > radius; }),
              all.end());
    return all;
}


// groups (within tolerance of their nearest) by index, until there are k
Neighbours brute_force_stable(const std::vector<PointXYZ>& points, const PointXYZ& q, size_t k, double tolerance) {
    auto all = brute_force(points, q);

    Neighbours result;
    for (auto first = all.begin(); first != all.end() && result.size() < k;) {
        const auto nearest = first->distance;
        auto last          = std::find_if(first, all.end(),
                                          [nearest, tolerance](const auto& n) { return n.distance - nearest > tolerance; });

        Neighbours group(first, last);
        std::sort(group.begin(), group.end(), [](const auto& a, const auto& b) { return a.index < b.index; });
        result.insert(result.end(), group.begin(), group.end());
        first = last;
    }
    return result;
}


// groups (within tolerance of their nearest) by index, of those within radius or as near as it
Neighbours brute_force_radius_stable(const std::vector<PointXYZ>& points, const PointXYZ& q, double radius,
                                     double tolerance) {
    auto all = brute_force_stable(points, q, points.size(), tolerance);
    all.erase(std::remove_if(all.begin(), all.end(),
                             [radius, tolerance](const auto& n) { return n.distance - radius > tolerance; }),
              all.end());
    return all;
}


std::vector<PointXYZ> random_points_on_unit_sphere(size_t n, unsigned seed) {
    std::mt19937 gen(seed);
    std::uniform_real_distribution<double> lon(-180., 180.);
    std::uniform_real_distribution<double> sinlat(-1., 1.);

    projection::LonLatToXYZ to_xyz(new figure::Sphere(1.));

    std::vector<PointXYZ> points;
    points.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        points.emplace_back(to_xyz.fwd(PointLonLat{lon(gen), std::asin(sinlat(gen)) * 180. / M_PI}));
    }
    return points;
}


// the k-d tree loader is the library's (LibEcKitGeo::searchCacheLoader): this test runs for each (see CMakeLists.txt)


// points along the X axis: 0, 1, 2, 3 and 10
const std::vector<PointXYZ> LINE{{0., 0., 0.}, {1., 0., 0.}, {2., 0., 0.}, {3., 0., 0.}, {10., 0., 0.}};


CASE("Search: examples") {
    const Search search(LINE);
    EXPECT(search.size() == LINE.size());

    SECTION("search_nn: nearest point") {
        auto a = search.search_nn(PointXYZ{0.4, 0., 0.});
        EXPECT(a.index == 0);
        EXPECT(a.point == LINE[0]);
        EXPECT(approx(a.distance, 0.4));

        auto b = search.search_nn(PointXYZ{9., 1., 0.});
        EXPECT(b.index == 4);
        EXPECT(approx(b.distance, std::sqrt(2.)));
    }

    SECTION("search_knn: k nearest points, by increasing distance") {
        EXPECT(indices(search.search_knn(PointXYZ{1.4, 0., 0.}, 2)) == std::vector<size_t>({1, 2}));
        EXPECT(indices(search.search_knn(PointXYZ{1.4, 0., 0.}, 3)) == std::vector<size_t>({1, 2, 0}));
        EXPECT(indices(search.search_knn(PointXYZ{1.4, 0., 0.}, 1)) == std::vector<size_t>({1}));

        // k = 0: nothing; k > size: everything
        EXPECT(search.search_knn(PointXYZ{1.4, 0., 0.}, 0).empty());
        EXPECT(indices(search.search_knn(PointXYZ{1.4, 0., 0.}, 100)) == std::vector<size_t>({1, 2, 0, 3, 4}));
    }

    SECTION("search_radius: points within radius (inclusive), by increasing distance") {
        EXPECT(indices(search.search_radius(PointXYZ{0., 0., 0.}, 1.5)) == std::vector<size_t>({0, 1}));
        EXPECT(indices(search.search_radius(PointXYZ{0., 0., 0.}, 1.)) == std::vector<size_t>({0, 1}));
        EXPECT(indices(search.search_radius(PointXYZ{2.9, 0., 0.}, 1.)) == std::vector<size_t>({3, 2}));
        EXPECT(indices(search.search_radius(PointXYZ{2., 0., 0.}, 0.)) == std::vector<size_t>({2}));
        EXPECT(search.search_radius(PointXYZ{6., 0., 0.}, 1.).empty());

        EXPECT_THROWS_AS(search.search_radius(PointXYZ{0., 0., 0.}, -1.), exception::SearchError);
    }

    SECTION("search_knn_or_radius: union") {
        // radius dominates
        EXPECT(indices(search.search_knn_or_radius(PointXYZ{0., 0., 0.}, 1, 2.5)) == std::vector<size_t>({0, 1, 2}));

        // k dominates
        EXPECT(indices(search.search_knn_or_radius(PointXYZ{0., 0., 0.}, 4, 0.5)) == std::vector<size_t>({0, 1, 2, 3}));

        // nothing within radius, still k nearest
        EXPECT(indices(search.search_knn_or_radius(PointXYZ{6., 0., 0.}, 1, 1.)) == std::vector<size_t>({3}));
    }

    SECTION("search_knn_and_radius: intersection") {
        // radius limits
        EXPECT(indices(search.search_knn_and_radius(PointXYZ{0., 0., 0.}, 3, 1.5)) == std::vector<size_t>({0, 1}));

        // k limits
        EXPECT(indices(search.search_knn_and_radius(PointXYZ{0., 0., 0.}, 2, 100.)) == std::vector<size_t>({0, 1}));

        // nothing within radius
        EXPECT(search.search_knn_and_radius(PointXYZ{6., 0., 0.}, 2, 1.).empty());
    }
}


CASE("Search: search(point), configured behaviour") {
    const PointXYZ q{1.4, 0., 0.};

    auto make = [](const spec::Custom::container_type& c) { return std::make_unique<Search>(LINE, spec::Custom{c}); };

    SECTION("nn (default)") {
        auto search = make({});
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1}));

        EXPECT(indices(make({{"search", "nn"}})->search(q)) == std::vector<size_t>({1}));
    }

    SECTION("knn") {
        auto search = make({{"search", "knn"}, {"search-k", 3}});
        EXPECT(search->search(q) == search->search_knn(q, 3));
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1, 2, 0}));
    }

    SECTION("radius") {
        auto search = make({{"search", "radius"}, {"search-radius", 1.5}});
        EXPECT(search->search(q) == search->search_radius(q, 1.5));
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1, 2, 0}));
    }

    SECTION("knn_or_radius") {
        auto search = make({{"search", "knn_or_radius"}, {"search-k", 4}, {"search-radius", 0.5}});
        EXPECT(search->search(q) == search->search_knn_or_radius(q, 4, 0.5));
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1, 2, 0, 3}));
    }

    SECTION("knn_and_radius") {
        auto search = make({{"search", "knn_and_radius"}, {"search-k", 4}, {"search-radius", 0.5}});
        EXPECT(search->search(q) == search->search_knn_and_radius(q, 4, 0.5));
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1}));
    }

    SECTION("knn_or_same_radius") {
        auto search = make({{"search", "knn_or_same_radius"}, {"search-k", 2}, {"search-tolerance", 0.5}});
        EXPECT(search->search(q) == search->search_knn_or_same_radius(q, 2, 0.5));
        EXPECT(indices(search->search(q)) == std::vector<size_t>({1, 2}));
    }

    SECTION("knn_stable") {
        // points 1 and 2 as near, within tolerance
        const PointXYZ r{1.45, 0., 0.};
        auto search = make({{"search", "knn_stable"}, {"search-k", 1}, {"search-tolerance", 0.2}});
        EXPECT(search->search(r) == search->search_knn_stable(r, 1, 0.2));
        EXPECT(indices(search->search(r)) == std::vector<size_t>({1, 2}));
    }

    SECTION("radius_stable") {
        // point 2 as near as the radius, within tolerance
        const PointXYZ r{1.45, 0., 0.};
        auto search = make({{"search", "radius_stable"}, {"search-radius", 0.5}, {"search-tolerance", 0.2}});
        EXPECT(search->search(r) == search->search_radius_stable(r, 0.5, 0.2));
        EXPECT(indices(search->search(r)) == std::vector<size_t>({1, 2}));
        EXPECT(indices(search->search_radius(r, 0.5)) == std::vector<size_t>({1}));
    }

    SECTION("invalid configuration") {
        EXPECT_THROWS_AS(make({{"search", "unknown"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "radius"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "radius"}, {"search-radius", -1.}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_or_radius"}, {"search-k", 1}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_and_radius"}, {"search-radius", 1.}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_or_same_radius"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_or_same_radius"}, {"search-k", 1}, {"search-tolerance", -1.}}),
                         exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_stable"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "radius_stable"}}), exception::SearchError);
        EXPECT_THROWS_AS(make({{"search", "knn_stable"}, {"search-k", 1}, {"search-tolerance", -1.}}),
                         exception::SearchError);
    }

    SECTION("no points") {
        EXPECT_THROWS_AS(Search(std::vector<PointXYZ>{}), exception::SearchError);
    }
}


CASE("Search: search_knn_or_same_radius, all the points as near as the k nearest") {
    // around the origin (metres): four points at 1000, one 0.5 further (as near, within the default tolerance of 1),
    // and two further away
    const std::vector<PointXYZ> points{{1000., 0., 0.},  {0., 1000., 0.}, {-1000., 0., 0.}, {0., -1000., 0.},
                                       {0., 0., 1000.5}, {0., 0., 1500.}, {0., 0., -3000.}};
    const Search search(points);

    const PointXYZ origin{0., 0., 0.};

    SECTION("as near: all of them, not k") {
        EXPECT(indices(search.search_knn_or_same_radius(origin, 1)) == std::vector<size_t>({0, 1, 2, 3, 4}));
        EXPECT(indices(search.search_knn_or_same_radius(origin, 3)) == std::vector<size_t>({0, 1, 2, 3, 4}));
    }

    SECTION("not as near: the k nearest") {
        EXPECT(indices(search.search_knn_or_same_radius(origin, 6)) == std::vector<size_t>({0, 1, 2, 3, 4, 5}));
        EXPECT(search.search_knn_or_same_radius(origin, 6) == search.search_knn(origin, 6));
    }

    SECTION("tolerance") {
        // stricter: the point 0.5 further is not as near
        EXPECT(indices(search.search_knn_or_same_radius(origin, 2, 0.1)) == std::vector<size_t>({0, 1, 2, 3}));

        // looser: the point 500 further is as near
        EXPECT(indices(search.search_knn_or_same_radius(origin, 2, 500.)) == std::vector<size_t>({0, 1, 2, 3, 4, 5}));

        EXPECT_THROWS_AS(search.search_knn_or_same_radius(origin, 2, -1.), exception::SearchError);
    }

    SECTION("k = 0: nothing") {
        EXPECT(search.search_knn_or_same_radius(origin, 0).empty());
    }
}


CASE("Search: search_knn_stable, as near within tolerance by index") {
    // around the origin (metres), by increasing distance: 4 (999.9), 1 (1000), 2 (1000.2), 0 (1000.4), 3 and 5
    const std::vector<PointXYZ> points{{0., 0., 1000.4}, {1000., 0., 0.},  {0., 1000.2, 0.},
                                       {0., 0., -1500.}, {-999.9, 0., 0.}, {0., -3000., 0.}};
    const Search search(points);

    const PointXYZ origin{0., 0., 0.};

    SECTION("as near (the default tolerance): by index, not distance") {
        EXPECT(indices(search.search_knn(origin, 4)) == std::vector<size_t>({4, 1, 2, 0}));
        EXPECT(indices(search.search_knn_stable(origin, 4)) == std::vector<size_t>({0, 1, 2, 4}));
    }

    SECTION("as near as the kth: all of them, not k") {
        for (size_t k = 1; k <= 4; ++k) {
            EXPECT(indices(search.search_knn_stable(origin, k)) == std::vector<size_t>({0, 1, 2, 4}));
        }

        EXPECT(indices(search.search_knn_stable(origin, 5)) == std::vector<size_t>({0, 1, 2, 4, 3}));
        EXPECT(indices(search.search_knn_stable(origin, 6)) == std::vector<size_t>({0, 1, 2, 4, 3, 5}));
        EXPECT(indices(search.search_knn_stable(origin, 100)) == std::vector<size_t>({0, 1, 2, 4, 3, 5}));
    }

    SECTION("as near as the nearest of their group, not chained") {
        // consecutive distances 0.1, 0.2 and 0.2 apart, but 1000.2 is 0.3 from 999.9
        EXPECT(indices(search.search_knn_stable(origin, 1, 0.25)) == std::vector<size_t>({1, 4}));
        EXPECT(indices(search.search_knn_stable(origin, 3, 0.25)) == std::vector<size_t>({1, 4, 0, 2}));
    }

    SECTION("tolerance") {
        EXPECT(indices(search.search_knn_stable(origin, 1, 0.15)) == std::vector<size_t>({1, 4}));
        EXPECT(indices(search.search_knn_stable(origin, 3, 0.15)) == std::vector<size_t>({1, 4, 2}));

        // none: as search_knn, of distinct distances
        EXPECT(search.search_knn_stable(origin, 2, 0.) == search.search_knn(origin, 2));

        EXPECT_THROWS_AS(search.search_knn_stable(origin, 2, -1.), exception::SearchError);
    }

    SECTION("k = 0: nothing") {
        EXPECT(search.search_knn_stable(origin, 0).empty());
    }

    SECTION("search_radius_stable: within radius, or as near as it, by index if as near") {
        EXPECT(indices(search.search_radius_stable(origin, 1000.)) == std::vector<size_t>({0, 1, 2, 4}));

        EXPECT(indices(search.search_radius(origin, 999.95)) == std::vector<size_t>({4}));
        EXPECT(indices(search.search_radius_stable(origin, 999.95, 0.15)) == std::vector<size_t>({1, 4}));

        EXPECT(search.search_radius_stable(origin, 0.).empty());
        EXPECT_THROWS_AS(search.search_radius_stable(origin, -1.), exception::SearchError);
        EXPECT_THROWS_AS(search.search_radius_stable(origin, 1., -1.), exception::SearchError);
    }
}


CASE("Search: search_knn_stable, the same on any platform") {
    // on the Earth, between points of the same latitude (equidistant, so rounding decides the nearest) and at a pole
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom{{{"grid", "O16"}}}));
    const projection::LonLatToXYZ to_xyz(new figure::Sphere(grid->figure().R()));

    std::vector<PointLonLat> lonlat;
    std::vector<PointXYZ> points;
    for (const auto& p : *grid) {
        lonlat.push_back(std::get<PointLonLat>(p));
        points.push_back(to_xyz.fwd(lonlat.back()));
    }

    std::vector<PointXYZ> queries;
    std::vector<std::vector<size_t>> expected;
    for (size_t i = 1; i < lonlat.size(); ++i) {
        if (lonlat[i - 1].lat() == lonlat[i].lat()) {
            queries.push_back(to_xyz.fwd(PointLonLat{(lonlat[i - 1].lon() + lonlat[i].lon()) / 2., lonlat[i].lat()}));
            expected.push_back({i - 1, i});
        }
    }
    ASSERT(!queries.empty());

    // rounding of other platforms (libm, FMA, compilers), as points a few ulps off
    std::vector<PointXYZ> perturbed;
    for (const auto& p : points) {
        perturbed.emplace_back(std::nextafter(p.X(), 0.), std::nextafter(std::nextafter(p.Y(), 1e9), 1e9), p.Z());
    }

    const Search fast(points, spec::Custom{{{"search-fast-build", true}}});
    const Search insertion(points, spec::Custom{{{"search-fast-build", false}}});
    const Search other(perturbed);

    SECTION("as near: both, by index") {
        for (size_t i = 0; i < queries.size(); ++i) {
            EXPECT(indices(fast.search_knn_stable(queries[i], 1)) == expected[i]);
        }
    }

    SECTION("the same, of other k-d trees and rounding") {
        for (const auto& q : queries) {
            const auto a = fast.search_knn_stable(q, 4);
            EXPECT(insertion.search_knn_stable(q, 4) == a);
            EXPECT(indices(other.search_knn_stable(q, 4)) == indices(a));

            const auto r = fast.search_radius_stable(q, a.back().distance);
            EXPECT(insertion.search_radius_stable(q, a.back().distance) == r);
            EXPECT(indices(other.search_radius_stable(q, a.back().distance)) == indices(r));
        }
    }

    SECTION("a radius as the distance to both: both, by index") {
        for (size_t i = 0; i < queries.size(); ++i) {
            const auto d = fast.search_knn(queries[i], 1).front().distance;
            EXPECT(indices(fast.search_radius_stable(queries[i], d)) == expected[i]);
        }
    }

    SECTION("coincident points (a pole), by index") {
        std::unique_ptr<const Grid> g(GridFactory::build(spec::Custom{{{"grid", "30/30"}}}));
        const Search search(*g, spec::Custom{});

        const std::vector<size_t> north{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        EXPECT(indices(search.search_knn_stable(PointLonLat{0., 90.}, 1)) == north);
        EXPECT(indices(search.search_knn_stable(PointLonLat{0., 90.}, 12)) == north);
    }
}


CASE("Search: search(points), as search(point) for each") {
    const auto points = random_points_on_unit_sphere(1000, 42);

    std::vector<Point> queries;
    for (const auto& q : random_points_on_unit_sphere(200, 7)) {
        queries.emplace_back(q);
    }

    const Search search(points, spec::Custom{{{"search", "knn"}, {"search-k", 4}}});

    const auto result = search.search(queries);
    ASSERT(result.size() == queries.size());

    for (size_t i = 0; i < queries.size(); ++i) {
        EXPECT(result[i] == search.search(queries[i]));
    }

    EXPECT(search.search(std::vector<Point>{}).empty());
}


CASE("Search: concurrent queries, sharing a k-d tree") {
    const Search search(random_points_on_unit_sphere(5000, 3), spec::Custom{{{"R", 1.}}});
    const auto queries = random_points_on_unit_sphere(200, 4);

    std::vector<Search::Neighbours> expected;
    for (const auto& q : queries) {
        expected.emplace_back(search.search_knn(q, 5));
    }

    std::vector<std::vector<Search::Neighbours>> results(8);
    std::vector<std::thread> threads;
    for (auto& result : results) {
        threads.emplace_back([&search, &queries, &result]() {
            const Search nn(search, spec::Custom{{{"search", "knn"}, {"search-k", 5}}});
            for (const auto& q : queries) {
                result.emplace_back(nn.search(q));
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    for (const auto& result : results) {
        EXPECT(result == expected);
    }
}


CASE("KDTree::query_order: every point once, nearby points consecutively") {
    // two clusters, interleaved
    const std::vector<PointXYZ> points{{0., 0., 0.}, {10., 10., 10.}, {0.1, 0., 0.}, {10.1, 10., 10.}, {0., 0.1, 0.}};

    const auto order = search::KDTree::query_order(points);
    EXPECT(order == std::vector<size_t>({0, 2, 4, 1, 3}));

    EXPECT(search::KDTree::query_order(std::vector<PointXYZ>{}).empty());
    EXPECT(search::KDTree::query_order(std::vector<PointXYZ>{PointXYZ{1., 2., 3.}}) == std::vector<size_t>({0}));
}


CASE("Search: (lon, lat) points") {
    // unit sphere, as configured
    const spec::Custom spec{{{"R", 1.}}};

    projection::LonLatToXYZ to_xyz(new figure::Sphere(1.));
    const std::vector<PointXYZ> points{to_xyz.fwd(PointLonLat{0., 0.}), to_xyz.fwd(PointLonLat{90., 0.}),
                                       to_xyz.fwd(PointLonLat{180., 0.}), to_xyz.fwd(PointLonLat{0., 90.})};

    const Search search(points, spec);

    EXPECT(search.search_nn(PointLonLat{10., 10.}).index == 0);
    EXPECT(search.search_nn(PointLonLat{100., 10.}).index == 1);
    EXPECT(search.search_nn(PointLonLat{-170., 10.}).index == 2);
    EXPECT(search.search_nn(PointLonLat{0., 80.}).index == 3);

    // (lon, lat) and (X, Y, Z) queries are equivalent
    EXPECT(indices(search.search_knn(PointLonLat{45., 45.}, 4)) ==
           indices(search.search_knn(to_xyz.fwd(PointLonLat{45., 45.}), 4)));

    // chord length between the pole and the equator, on the unit sphere (equator points are equidistant)
    auto r = search.search_radius(PointLonLat{0., 90.}, std::sqrt(2.) + 1e-9);
    EXPECT(r.size() == 4);
    EXPECT(r.front().index == 3);
    for (size_t i = 1; i < r.size(); ++i) {
        EXPECT(approx(r[i].distance, std::sqrt(2.), 1e-9));
    }

    EXPECT_THROWS_AS(search.search_nn(PointXY{0., 0.}), exception::SearchError);
}


CASE("Search: grid") {
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom{{{"grid", "30/30"}}}));
    ASSERT(grid);

    const Search search(*grid, spec::Custom{});
    EXPECT(search.size() == grid->size());

    const auto nx = 360 / 30;

    size_t index = 0;
    for (const auto& p : *grid) {
        const auto& q = std::get<PointLonLat>(p);

        auto nn = search.search_nn(q);
        EXPECT(approx(nn.distance, 0., 1e-6));

        // poles are represented by multiple (coincident) points
        if (q.pole()) {
            EXPECT(search.search_radius(q, 1.).size() == nx);
        }
        else {
            EXPECT(nn.index == index);
            EXPECT(search.search_radius(q, 1.).size() == 1);
        }

        ++index;
    }
}


CASE("Search: grid, on the grid figure") {
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom{{{"grid", "30/30"}}}));
    const auto R = grid->figure().R();  // spherical Earth

    const Search search(*grid, spec::Custom{});

    // equidistant to two points on the equator (lon = 0 and 30): chords subtending 15 degrees
    auto knn = search.search_knn(PointLonLat{15., 0.}, 2);
    EXPECT(knn.size() == 2);

    for (const auto& n : knn) {
        EXPECT(approx(n.distance, 2. * R * std::sin(7.5 * M_PI / 180.), 1e-6));
    }
}


CASE("Search: grid points find themselves, on their figure") {
    std::vector<std::string> grids{R"({"grid": [30, 30]})", R"({"grid": [30, 30], "figure": "wgs84"})"};

    if (ProjectionFactory::has_type("proj")) {
        // (lon, lat) on the PROJ target CRS, and geocentric points
        grids.emplace_back("swisslv95");
        grids.emplace_back(
            R"({"type": "regular_xy", "grid": [1000000, 1000000], "bounding_box_xy": [-2000000, -2000000, 2000000, 2000000],)"
            R"( "projection": {"type": "proj", "source": "EPSG:3857", "target": "+proj=geocent +ellps=WGS84"}})");
    }

    for (const auto& g : grids) {
        std::unique_ptr<const Grid> grid(GridFactory::make_from_string(g));
        const Search search(*grid, spec::Custom{});

        for (const auto& p : *grid) {
            EXPECT(search.search_nn(p).distance < 1e-6);
        }
    }
}


CASE("Search: grid points off the figure (space_view) not searched") {
    // a sector across the west edge of the visible disc, of points off it (NaN)
    std::unique_ptr<const Grid> grid(GridFactory::make_from_string(
        R"({"dx":3622,"dy":3622,"nr":6.6107,"nx":12,"ny":4,"type":"space_view","xo":40,"xp":1856,"yo":1854,"yp":1856})"));

    std::vector<size_t> on;
    size_t i = 0;
    for (const auto& p : *grid) {
        if (const auto q = std::get<PointLonLat>(p); std::isfinite(q.lat()) && std::isfinite(q.lon())) {
            on.push_back(i);
        }
        ++i;
    }

    EXPECT(0 < on.size() && on.size() < grid->size());

    const std::vector<std::string> loaders{"memory", "mapped-file"};
    for (const auto& loader : loaders) {
        const Search search(*grid, spec::Custom{}, Search::Storage{loader, Search::Storage::library().files});
        EXPECT_EQUAL(search.size(), grid->size());

        // the points on the figure find themselves, by their grid index
        for (auto j : on) {
            const auto n = search.search_nn(grid->point(j));
            EXPECT_EQUAL(n.index, j);
            EXPECT(n.distance < 1e-6);
        }

        // the nearest points are of these only
        const auto all = search.search_knn(grid->point(on.front()), grid->size());
        EXPECT_EQUAL(all.size(), on.size());
        for (const auto& n : all) {
            EXPECT(std::isfinite(n.distance));
        }

        // a column per grid point, the neighbours of the points on the figure only
        std::vector<PointLonLat> queries;
        for (auto j : on) {
            queries.push_back(std::get<PointLonLat>(grid->point(j)));
        }

        const auto csr = Search(search, spec::Custom{{"search", "knn"}, {"search-k", 4}}).csr_search(queries);
        EXPECT_EQUAL(csr.rows(), on.size());
        EXPECT_EQUAL(csr.cols, grid->size());
        EXPECT_EQUAL(csr.size(), 4 * on.size());
        for (auto j : csr.indices) {
            EXPECT(std::binary_search(on.begin(), on.end(), static_cast<size_t>(j)));
        }
    }
}


CASE("Grid::search") {
    std::unique_ptr<const Grid> grid(GridFactory::build(spec::Custom{{{"grid", "30/30"}}}));

    // the same search, for the grid lifetime
    const auto& search = grid->search();
    EXPECT(&search == &grid->search());
    EXPECT(search.size() == grid->size());

    const Search reference(*grid, spec::Custom{});

    // away from ties (e.g. the poles, represented by coincident points)
    for (const auto& p : {PointLonLat{14., 1.}, PointLonLat{-100., 44.}, PointLonLat{170., -50.}}) {
        auto a = search.search_knn(p, 4);
        auto b = reference.search_knn(p, 4);

        EXPECT(indices(a) == indices(b));
        for (size_t i = 0; i < a.size(); ++i) {
            EXPECT(approx(a[i].distance, b[i].distance, 1e-6));
        }
    }
}


CASE("Search: compared to brute force") {
    // points of fixed seeds (reproducible), their k-d trees built: the cache files are removed (see below)
    const auto queries = random_points_on_unit_sphere(50, 7);

    constexpr size_t k   = 7;
    constexpr double rad = 0.2;

    const std::vector<bool> fasts{true, false};
    for (bool fast : fasts) {
        SECTION(fast ? "fast build" : "build by insertion") {
            const auto points = random_points_on_unit_sphere(1000, fast ? 11 : 13);

            const Search search(points, spec::Custom{{{"search-fast-build", fast}}});
            EXPECT(search.size() == points.size());

            for (const auto& q : queries) {
                const auto all = brute_force(points, q);

                auto nn = search.search_nn(q);
                EXPECT(nn.index == all.front().index);
                EXPECT(approx(nn.distance, all.front().distance));
                EXPECT(nn.point == points[nn.index]);

                EXPECT(search.search_knn(q, k) == brute_force_knn(points, q, k));
                EXPECT(search.search_radius(q, rad) == brute_force_radius(points, q, rad));

                // union/intersection of prefixes (by distance) of the same sorted list: the longest/shortest
                auto knn    = brute_force_knn(points, q, k);
                auto radius = brute_force_radius(points, q, rad);
                EXPECT(search.search_knn_or_radius(q, k, rad) == (knn.size() > radius.size() ? knn : radius));
                EXPECT(search.search_knn_and_radius(q, k, rad) == (knn.size() < radius.size() ? knn : radius));

                // groups of distances within tol (of unit sphere points, about a tenth apart)
                constexpr double tol = 0.01;
                EXPECT(search.search_knn_stable(q, k, tol) == brute_force_stable(points, q, k, tol));
                EXPECT(search.search_radius_stable(q, rad, tol) == brute_force_radius_stable(points, q, rad, tol));
            }

            // not left in the cache directory (so built on every run)
            if (const auto* cached = dynamic_cast<const search::KDTreeCache*>(&search.kdtree()); cached != nullptr) {
                cached->path().unlink(false);
            }
        }
    }
}


}  // namespace eckit::geo::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
