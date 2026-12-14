// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#ifndef SPNodeInfo_H
#define SPNodeInfo_H

#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>

namespace eckit {


namespace sptree {

template <class T, class = void>
struct is_less_comparable : std::false_type {};

template <class T>
struct is_less_comparable<T, std::void_t<decltype(std::declval<const T&>() < std::declval<const T&>())>>
    : std::true_type {};

}  // namespace sptree


template <class Traits, class NodeType>
class SPNode;

template <class Traits>
class SPTreeIterator;

template <class Traits>
class SPValue;

template <class Traits, class NodeType>
struct SPNodeInfo {

    using Point   = typename Traits::Point;
    using Payload = typename Traits::Payload;
    using Alloc   = typename Traits::Alloc;
    using Value   = SPValue<Traits>;
    using ID      = typename Alloc::Ptr;

    using Node = NodeType;

    const Node* node_;
    ID id_;
    double distance_;

public:

    SPNodeInfo() : node_(0), id_(0), distance_(0) {}

    SPNodeInfo(const Node* node, ID id, double distance) : node_(node), id_(id), distance_(distance) {}

    ID id() const { return id_; }

    // By distance, then as before(), so the results don't depend on the tree's build or the order of the search
    bool operator<(const SPNodeInfo& other) const {
        if (distance_ != other.distance_) {
            return distance_ < other.distance_;
        }
        return before(value(), other.value());
    }

    // Order of equally near values: by coordinates, then by payload if it is comparable (it isn't required to be, so
    // otherwise points of the same coordinates are not ordered)
    static bool before(const Value& a, const Value& b) {
        for (size_t i = 0; i < Point::DIMS; ++i) {
            if (a.point().x(i) != b.point().x(i)) {
                return a.point().x(i) < b.point().x(i);
            }
        }

        if constexpr (sptree::is_less_comparable<Payload>::value) {
            return a.payload() < b.payload();
        }

        return false;
    }

    using NodeList = std::vector<SPNodeInfo>;

    const Point& point() const { return node_->point(); }
    const Payload& payload() const { return node_->payload(); }
    const Value& value() const { return node_->value(); }

    double distance() const { return distance_; }

    friend std::ostream& operator<<(std::ostream& s, const SPNodeInfo& p) {
        s << "[value=" << p.value() << ",distance=" << p.distance() << "]";
        return s;
    }
};


}  // namespace eckit


#endif
