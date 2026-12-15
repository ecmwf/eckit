// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

#include "eckit/container/KDTree.h"
#include "eckit/filesystem/PathName.h"
#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Point.h"
#include "eckit/testing/Test.h"


namespace eckit::geo::test {


//----------------------------------------------------------------------------------------------------------------------

struct TestTreeTrait {
    using Point   = geo::PointXY;
    using Payload = double;
};

//----------------------------------------------------------------------------------------------------------------------

/// \brief Class used to test whether any point in a kd-tree lies in the interior of an
/// axis-aligned box.
template <typename TreeTrait>
struct PointInBoxInteriorFinder {
    using KDTree = KDTreeX<TreeTrait>;
    using Point  = typename KDTree::Point;
    using Alloc  = typename KDTree::Alloc;
    using Node   = typename KDTree::Node;

    /// \brief Returns true if any point in \p tree lies in the interior of the specified
    /// axis-aligned box.
    ///
    /// \param tree
    ///   Tree to search.
    /// \param lbound
    ///   Lower-left corner of the axis-aligned box.
    /// \param ubound
    ///   Upper-right corner of the axis-aligned box.
    static bool isAnyPointInBoxInterior(const KDTree& tree, const Point& lbound, const Point& ubound) {
        if (!tree.root_) {
            return false;
        }

        auto& alloc = tree.alloc_;
        auto* root  = alloc.convert(tree.root_, static_cast<Node*>(nullptr));
        ASSERT(root != nullptr);

        return isAnyPointInBoxInterior(root, alloc, lbound, ubound);
    }

private:

    /// \brief Returns true if the point stored in \p node or any of its descendants lies in the
    /// interior of the axis-aligned box with bottom-left and top-right corners at
    /// \p lbound and \p ubound.
    static bool isAnyPointInBoxInterior(const Node* node, Alloc& alloc, const Point& lbound, const Point& ubound) {
        if (node == nullptr) {
            return false;
        }

        const auto& point = node->value().point();

        if (isPointInBoxInterior(point, lbound, ubound)) {
            return true;
        }

        const size_t axis = node->axis();

        return (lbound.x(axis) < point.x(axis) && isAnyPointInBoxInterior(node->left(alloc), alloc, lbound, ubound)) ||
               (ubound.x(axis) > point.x(axis) && isAnyPointInBoxInterior(node->right(alloc), alloc, lbound, ubound));
    }

    /// \brief Returns true if \p point is in the interior of the axis-aligned box
    /// with bottom-left and top-right corners at \p lbound and \p ubound.
    static bool isPointInBoxInterior(const Point& point, const Point& lbound, const Point& ubound) {
        for (size_t d = 0; d < Point::DIMS; ++d) {
            if (point.x(d) <= lbound.x(d) || point.x(d) >= ubound.x(d)) {
                return false;
            }
        }
        return true;
    }
};

//----------------------------------------------------------------------------------------------------------------------

/// \brief Returns true if any point in \p tree is in the interior of the axis-aligned box
/// with bottom-left and top-right corners at \p lbound and \p ubound.
template <typename TreeTraits>
bool isAnyPointInBoxInterior(const KDTreeX<TreeTraits>& tree, const typename KDTreeX<TreeTraits>::Point& lbound,
                             const typename KDTreeX<TreeTraits>::Point& ubound) {
    return PointInBoxInteriorFinder<TreeTraits>::isAnyPointInBoxInterior(tree, lbound, ubound);
}

//----------------------------------------------------------------------------------------------------------------------

CASE("test_eckit_container_kdtree_constructor") {
    using Tree  = KDTreeMemory<TestTreeTrait>;
    using Point = Tree::PointType;

    // build k-d tree (offline)
    Tree kd;
    std::vector<Tree::Value> points;
    for (size_t i = 0; i < 10; ++i) {
        for (size_t j = 0; j < 10; ++j) {
            points.emplace_back(Point{static_cast<double>(i), static_cast<double>(j)}, 99.9);
        }
    }
    kd.build(points.begin(), points.end());

    EXPECT(kd.size() == points.size());

    // pick a point
    auto ref = points[points.size() / 2].point();

    SECTION("test single closest point") {
        // a point similar to an existing one
        EXPECT(points_equal(ref, kd.nearestNeighbour(ref + Point{0.1, 0.1}).point()));

        // exact match to a point
        EXPECT(points_equal(ref, kd.nearestNeighbour(ref).point()));

        // off the scale, i.e. not within a group of points (+)
        auto east = points.back().point() + Point{1000., 0.};
        EXPECT(points_equal(points.back().point(), kd.nearestNeighbour(east).point()));

        // off the scale, i.e. not within a group of points (-)
        auto west = points.front().point() + Point{-1000., 0.};
        EXPECT(points_equal(points.front().point(), kd.nearestNeighbour(west).point()));
    }

    SECTION("test N nearest") {
        // move this point so it lies between four equally, make sure we differ by 0.5 along each axis
        auto test = ref + Point{0.5, 0.5};

        for (auto& near : kd.kNearestNeighbours(test, 4)) {
            auto diff = near.point() - test;
            for (size_t i = 0; i < Point::dimensions(); ++i) {
                EXPECT(Point::distance(Point{0., 0.}, diff, i) == 0.5);
            }
        }
    }

    SECTION("test a custom visitor") {
        // Test a custom visitor. The purpose of doing that in this test is to ensure that the public
        // interface of KDTree is sufficient to write a custom class traversing the tree.
        auto a      = Point{0.25, 0.25};
        auto lbound = ref - a;
        auto ubound = ref + a;
        EXPECT(isAnyPointInBoxInterior(kd, lbound, ubound));

        auto b = Point{0.5, 0.5};
        lbound = lbound + b;
        ubound = ubound + b;
        EXPECT_NOT(isAnyPointInBoxInterior(kd, lbound, ubound));
    }
}

CASE("test_eckit_container_kdtree_insert") {
    using Tree  = KDTreeMemory<TestTreeTrait>;
    using Point = Tree::PointType;

    // build k-d tree (online)
    Tree kd;
    std::vector<Tree::Value> points;
    for (size_t i = 0; i < 10; ++i) {
        for (size_t j = 0; j < 10; ++j) {
            points.emplace_back(Point{static_cast<double>(i), static_cast<double>(j)}, 99.9);
            kd.insert(points.back());
        }
    }

    EXPECT(kd.size() == points.size());

    // pick a point
    auto ref = points[points.size() / 2].point();

    SECTION("test single closest point") {
        // a point similar to an existing one
        EXPECT(points_equal(ref, kd.nearestNeighbour(ref + Point{0.1, 0.1}).point()));

        // exact match to a point
        EXPECT(points_equal(ref, kd.nearestNeighbour(ref).point()));

        // off the scale, i.e. not within a group of points (+)
        auto east = points.back().point() + Point{1000., 0.};
        EXPECT(points_equal(points.back().point(), kd.nearestNeighbour(east).point()));

        // off the scale, i.e. not within a group of points (-)
        auto west = points.front().point() + Point{-1000., 0.};
        EXPECT(points_equal(points.front().point(), kd.nearestNeighbour(west).point()));
    }

    SECTION("test N nearest") {
        // move this point so it lies between four equally, make sure we differ by 0.5 along each axis
        auto test = ref + Point{0.5, 0.5};

        for (auto& near : kd.kNearestNeighbours(test, 4)) {
            auto diff = near.point() - test;
            for (size_t i = 0; i < Point::dimensions(); ++i) {
                EXPECT(Point::distance(Point{0., 0.}, diff, i) == 0.5);
            }
        }
    }
}

CASE("test_kdtree_mapped") {
    using Tree  = KDTreeMapped<TestTreeTrait>;
    using Point = Tree::PointType;

    std::vector<Tree::Value> points;
    for (size_t i = 0; i < 10; ++i) {
        for (size_t j = 0; j < 10; ++j) {
            points.emplace_back(Point{static_cast<double>(i), static_cast<double>(j)}, 99.9);
        }
    }

    // pick a point
    auto ref = points[points.size() / 2].point();

    auto passTest = [&](Tree& kd, const Point& p) -> bool {
        // perturb it a little
        // we should find the same point
        return points_equal(kd.nearestNeighbour(p + Point{0.1, 0.1}).point(), p);
    };

    PathName path("test_kdtree_mapped.kdtree");

    // Write file with k-d tree
    {
        if (path.exists()) {
            path.unlink();
        }

        Tree kd(path, points.size(), 0);
        EXPECT(kd.empty());

        kd.build(points);

        EXPECT(kd.size() == points.size());
        EXPECT(passTest(kd, ref));
    }

    // Load file with k-d tree
    {
        Tree kd(path, 0, 0);

        // Cannot insert point as the tree is readonly
        EXPECT_THROWS_AS(kd.insert(points.front()), AssertionFailed);

        // Cannot build with points as the tree is readonly
        EXPECT_THROWS_AS(kd.build(points), AssertionFailed);

        EXPECT(kd.size() == points.size());
        EXPECT(passTest(kd, ref));
    }

    // not left behind
    path.unlink();
}

CASE("test_kdtree_iterate_empty") {
    using Tree = KDTreeMemory<TestTreeTrait>;

    size_t count = 0;
    Tree kd;
    for (auto& item : kd) {
        count++;
    }
    EXPECT(count == 0);
    EXPECT(kd.empty());
}

//----------------------------------------------------------------------------------------------------------------------

// Searches with points exactly as near: they are ordered by coordinates, then by payload if comparable, whatever the
// tree's build or the order of the search (before, their order was not defined and changed with the candidate queue,
// see ecmwf/atlas#506). Results are checked against a brute force search in that order.


struct IndexTreeTrait {
    using Point   = PointXYZ;
    using Payload = size_t;
};


using IndexTree = KDTreeMemory<IndexTreeTrait>;


// Indices of the points nearest first, those as near ordered by coordinates, then by index
std::vector<size_t> brute_force(const std::vector<PointXYZ>& points, const PointXYZ& p) {
    std::vector<size_t> order(points.size());
    std::iota(order.begin(), order.end(), 0);

    std::sort(order.begin(), order.end(), [&points, &p](size_t a, size_t b) {
        const auto da = PointXYZ::distance(p, points[a]);
        const auto db = PointXYZ::distance(p, points[b]);
        if (da != db) {
            return da < db;
        }

        for (size_t i = 0; i < PointXYZ::DIMS; ++i) {
            if (points[a].x(i) != points[b].x(i)) {
                return points[a].x(i) < points[b].x(i);
            }
        }

        return a < b;
    });

    return order;
}


std::vector<size_t> payloads(const IndexTree::NodeList& list) {
    std::vector<size_t> result;
    result.reserve(list.size());

    for (const auto& info : list) {
        result.push_back(info.payload());
    }

    return result;
}


void check_nearest(IndexTree& tree, const std::vector<PointXYZ>& points, const PointXYZ& p) {
    const auto expected = brute_force(points, p);
    EXPECT_EQUAL(tree.nearestNeighbour(p).payload(), expected.front());
}


void check_k_nearest(IndexTree& tree, const std::vector<PointXYZ>& points, const PointXYZ& p, size_t k) {
    const auto list = tree.kNearestNeighbours(p, k);

    auto expected = brute_force(points, p);
    expected.resize(std::min(k, points.size()));

    EXPECT(payloads(list) == expected);

    for (const auto& info : list) {
        EXPECT_EQUAL(info.distance(), PointXYZ::distance(p, points[info.payload()]));
    }
}


void check_in_sphere(IndexTree& tree, const std::vector<PointXYZ>& points, const PointXYZ& p, double radius) {
    const auto list = tree.findInSphere(p, radius);

    std::vector<size_t> expected;
    for (const auto& i : brute_force(points, p)) {
        if (PointXYZ::distance(p, points[i]) <= radius) {
            expected.push_back(i);
        }
    }

    EXPECT(payloads(list) == expected);
}


void check_all(IndexTree& tree, const std::vector<PointXYZ>& points, const std::vector<PointXYZ>& queries, size_t kmax,
               const std::vector<double>& radii) {
    for (const auto& p : queries) {
        check_nearest(tree, points, p);

        for (size_t k = 0; k <= kmax; ++k) {
            check_k_nearest(tree, points, p, k);
        }

        check_k_nearest(tree, points, p, points.size());
        check_k_nearest(tree, points, p, points.size() + 1);

        for (const auto& radius : radii) {
            check_in_sphere(tree, points, p, radius);
        }
    }
}


// Trees built at once and by insertion (a different structure, so a different order of visiting the points)
std::vector<IndexTree> make_trees(const std::vector<PointXYZ>& points) {
    std::vector<IndexTree::Value> values;
    for (size_t i = 0; i < points.size(); ++i) {
        values.emplace_back(points[i], i);
    }

    std::vector<IndexTree> trees(2);

    trees[0].build(values.begin(), values.end());

    for (const auto& value : values) {
        trees[1].insert(value);
    }

    return trees;
}


std::vector<PointXYZ> lattice() {
    // 10x10 lattice (z = 0): around a cell's centre, points are as near by fours (and eights) exactly
    std::vector<PointXYZ> points;
    for (size_t i = 0; i < 10; ++i) {
        for (size_t j = 0; j < 10; ++j) {
            points.emplace_back(static_cast<double>(i), static_cast<double>(j), 0.);
        }
    }

    return points;
}


CASE("k nearest and in sphere, points as near on a lattice") {
    const auto points = lattice();

    const std::vector<PointXYZ> queries{PointXYZ{4.5, 4.5, 0.}, PointXYZ{4., 4., 0.}, PointXYZ{0., 0., 0.},
                                        PointXYZ{9.5, 4.5, 0.}, PointXYZ{-3., 4.5, 0.}};

    const std::vector<double> radii{0., 0.5, 1., std::sqrt(0.5), std::sqrt(2.5), 3.};

    for (auto& tree : make_trees(points)) {
        check_all(tree, points, queries, 20, radii);

        // the 4 nearest the centre of a cell are exactly as near: the cell's corners, by coordinates
        const std::vector<size_t> corners{44, 45, 54, 55};
        EXPECT(payloads(tree.kNearestNeighbours(PointXYZ{4.5, 4.5, 0.}, 4)) == corners);
        EXPECT_EQUAL(tree.nearestNeighbour(PointXYZ{4.5, 4.5, 0.}).payload(), corners.front());
    }
}


CASE("k nearest and in sphere, points as near and duplicated") {
    // the lattice twice: points of the same coordinates ordered by payload (comparable)
    auto points = lattice();
    points.insert(points.end(), points.begin(), points.end());

    const std::vector<PointXYZ> queries{PointXYZ{4.5, 4.5, 0.}, PointXYZ{4., 4., 0.}, PointXYZ{9.5, 4.5, 0.}};

    const std::vector<double> radii{0., 1., std::sqrt(0.5), 3.};

    for (auto& tree : make_trees(points)) {
        check_all(tree, points, queries, 20, radii);

        const std::vector<size_t> corners{44, 144, 45, 145, 54, 154, 55, 155};
        EXPECT(payloads(tree.kNearestNeighbours(PointXYZ{4.5, 4.5, 0.}, 8)) == corners);
    }
}


CASE("k nearest, points as near, payload not comparable") {
    // a payload isn't required to be comparable: points as near are still ordered by coordinates
    struct Label {
        size_t index;
    };

    struct LabelTreeTrait {
        using Point   = PointXYZ;
        using Payload = Label;
    };

    const auto points = lattice();

    std::vector<KDTreeMemory<LabelTreeTrait>::Value> values;
    for (size_t i = 0; i < points.size(); ++i) {
        values.emplace_back(points[i], Label{i});
    }

    KDTreeMemory<LabelTreeTrait> tree;
    tree.build(values.begin(), values.end());

    const auto list = tree.kNearestNeighbours(PointXYZ{4.5, 4.5, 0.}, 4);

    const std::vector<size_t> corners{44, 45, 54, 55};
    EXPECT_EQUAL(list.size(), corners.size());

    for (size_t i = 0; i < corners.size(); ++i) {
        EXPECT_EQUAL(list[i].payload().index, corners[i]);
    }

    EXPECT_EQUAL(tree.nearestNeighbour(PointXYZ{4.5, 4.5, 0.}).payload().index, corners.front());
}


CASE("k nearest and in sphere, points as near mirrored about a meridian") {
    // rows of points on the unit sphere mirrored about the 180 meridian (as of a Gaussian grid, which is how atlas'
    // k-d tree test found it): mirrored points (y and -y) are as near a point of the meridian (y = 0) to the last bit
    const double degree = std::atan(1.) / 45.;

    std::vector<PointXYZ> points;
    for (size_t row = 0; row < 6; ++row) {
        const double lat = (32.5 + 5. * static_cast<double>(row)) * degree;

        // rows alternately with a point on the meridian, and with the points either side of it
        const double offset = row % 2 == 0 ? 0. : 2.5;

        for (size_t j = 0; j < 8; ++j) {
            const double lon = (offset + 5. * static_cast<double>(j)) * degree;

            const double x = -std::cos(lat) * std::cos(lon);
            const double y = std::cos(lat) * std::sin(lon);
            const double z = std::sin(lat);

            points.emplace_back(x, y, z);
            if (lon > 0.) {
                points.emplace_back(x, -y, z);
            }
        }
    }

    const std::vector<PointXYZ> queries{
        PointXYZ{-std::cos(45. * degree), 0., std::sin(45. * degree)},
        PointXYZ{-std::cos(40. * degree), 0., std::sin(40. * degree)},
        PointXYZ{-std::cos(47.5 * degree), 0., std::sin(47.5 * degree)},
    };

    const std::vector<double> radii{0.01, 0.05, 0.1, 0.2, 2.};

    for (auto& tree : make_trees(points)) {
        check_all(tree, points, queries, 24, radii);

        // the condition itself: of the 4 nearest, some exactly as near, mirrored (y < 0 first)
        const auto result = payloads(tree.kNearestNeighbours(queries[0], 4));
        EXPECT_EQUAL(result.size(), 4);

        size_t mirrored = 0;

        for (size_t i = 1; i < result.size(); ++i) {
            const auto& a = points[result[i - 1]];
            const auto& b = points[result[i]];

            if (PointXYZ::distance(queries[0], a) == PointXYZ::distance(queries[0], b)) {
                EXPECT(points_equal(a, PointXYZ{b.X(), -b.Y(), b.Z()}));
                EXPECT(a.Y() < b.Y());
                ++mirrored;
            }
        }

        EXPECT(mirrored > 0);
    }
}


//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::geo::test

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
