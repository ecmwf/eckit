// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include "eckit/geo/range/Regular.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/util.h"
#include "eckit/geo/util/mutex.h"
#include "eckit/types/FloatCompare.h"


namespace eckit::geo::range {


namespace {


struct lock_tag;  // of this file's mutex
using lock_type = util::lock_type<lock_tag>;


}  // namespace


namespace detail {


/// A multiple of inc, the nearest to target (up or down); a multiple within precision is the target (e.g. of bounds
/// encoded to the microdegree, truncated inwards), unless the increment is too small to tell
Fraction adjust(const Fraction& target, const Fraction& inc, bool up, double precision = 0.) {
    auto r = target / inc;

    // (compared as fractions, exactly: the precision is a decimal, e.g. 2e-6 is 1/500000)
    if (const Fraction p{precision}; 0. < precision && p + p < Fraction::abs(inc)) {
        if (const auto m = Fraction{static_cast<Fraction::value_type>(std::llround(static_cast<double>(r)))};
            Fraction::abs(target - m * inc) <= p) {
            return m * inc;
        }
    }

    auto n = r.integralPart() + ((r.integer() || (r > 0) != up) ? 0 : up ? 1 : -1);

    return n * inc;
}


/// The offset of the values from the multiples of inc (as the reference), in [0, |inc|)
Fraction shift(const Fraction& ref, const Fraction& inc) {
    auto s = (ref / inc).decimalPart() * inc;
    return s < 0 ? s + Fraction::abs(inc) : s;
}


size_t N(Fraction inc, Fraction a, Fraction b) {
    return static_cast<size_t>(inc == 0 ? 1 : (Fraction::abs((b - a) / inc)).integralPart() + 1);
}


/// The first and last values (multiples of inc from shift) within [lo, hi], if any; values at the bounds (within
/// PointLonLat::EPS, as Gaussian latitudes crops) are within
std::optional<std::pair<Fraction, Fraction>> within(Fraction inc, const Fraction& shift, double lo, double hi) {
    inc = Fraction::abs(inc);

    auto first = shift + adjust(Fraction{lo} - shift, inc, true);
    auto last  = shift + adjust(Fraction{hi} - shift, inc, false);

    if (types::is_approximately_equal<double>(first - inc, lo, PointLonLat::EPS)) {
        first = first - inc;
    }

    if (types::is_approximately_equal<double>(last + inc, hi, PointLonLat::EPS)) {
        last = last + inc;
    }

    return first <= last ? std::make_optional(std::make_pair(first, last)) : std::nullopt;
}


struct Plain final : Regular::Implementation {
    using Implementation::Implementation;
};


struct Cropped final : Regular {
    explicit Cropped(std::unique_ptr<Implementation> impl) : Regular(std::move(impl)) {}
};


struct RegularLatitude final : Regular::Implementation {
    using Implementation::Implementation;

    Regular* make_cropped_range(double crop_a, double crop_b) const override {
        std::unique_ptr<Regular> x{Implementation::make_cropped_range(crop_a, crop_b)};
        return x->size() == 0 ? range::RegularLatitude::make_empty_range(x->af(), x->bf())
                              : new range::RegularLatitude(x->increment(), x->af(), x->bf(), x->af());
    }

    static std::unique_ptr<RegularLatitude> make_empty(Fraction a, Fraction b) {
        const RegularLatitude range(b - a, a, b, a);
        return std::make_unique<RegularLatitude>(range, range.a_, range.b_, 0);
    }

    // at the pole, or past it by the next value (not at it, which would be a value of its own)
    bool includesNorthPole() const override {
        const double max = this->max();
        return types::is_approximately_equal(max, NORTH_POLE.lat()) ||
               types::is_strictly_greater<double>(max + Fraction::abs(inc_), NORTH_POLE.lat());
    }

    bool includesSouthPole() const override {
        const double min = this->min();
        return types::is_approximately_equal(min, SOUTH_POLE.lat()) ||
               types::is_strictly_greater<double>(SOUTH_POLE.lat(), min - Fraction::abs(inc_));
    }
};


struct RegularLongitude final : Regular::Implementation {
    RegularLongitude(const RegularLongitude& other, Fraction a, Fraction b, size_t size) :
        Implementation(other, a, b, size), periodic_(other.periodic_) {}

    RegularLongitude(Fraction inc, Fraction a, Fraction b, Fraction ref) : Implementation(inc, a, b, ref) {
        // (a single value has no increment, so isn't periodic)
        if (size_ > 1 && Fraction::abs(b_ - a_ + inc_) >= PERIOD) {
            const auto inc  = Fraction::abs(inc_);
            const auto span = adjust(PERIOD, inc, true) - inc;

            if (a_ < b_) {
                b_ = a_ + span;
            }
            else {
                a_ = b_ + span;
            }

            size_     = N(inc_, a_, b_);
            periodic_ = true;
        }
    }

    Regular* make_cropped_range(double crop_a, double crop_b) const override {
        if (periodic()) {
            if (!types::is_approximately_equal(crop_a, crop_b)) {
                return new range::RegularLongitude(inc_, crop_a, crop_b, a_);
            }

            // a single value (of any period), if one of the values
            const auto value = PointLonLat::normalise_angle_to_minimum(crop_a, min());
            if (auto w = within(inc_, shift_, value, value)) {
                return new range::RegularLongitude(Fraction{0}, w->first, w->first, w->first);
            }

            return range::RegularLongitude::make_empty_range(crop_a, crop_b);
        }

        std::unique_ptr<Regular> x{Implementation::make_cropped_range(crop_a, crop_b)};

        return x->size() == 0 ? range::RegularLongitude::make_empty_range(x->af(), x->bf())
                              : new range::RegularLongitude(x->increment(), x->af(), x->bf(), x->af());
    }

    static std::unique_ptr<RegularLongitude> make_empty(Fraction a, Fraction b) {
        const RegularLongitude range(b - a, a, b, a);
        return std::make_unique<RegularLongitude>(range, range.a_, range.b_, 0);
    }

    bool periodic() const override { return periodic_; }

    bool periodic_ = false;
    const static Fraction PERIOD;
};


const Fraction RegularLongitude::PERIOD{360, 1};


}  // namespace detail


Regular::Implementation::Implementation(Fraction inc, Fraction a, Fraction b, Fraction ref) : inc_(inc), a_(a), b_(b) {
    if (types::is_approximately_equal<double>(inc_, 0.) ||
        types::is_approximately_lesser_or_equal<double>((b_ - a_) * inc_, 0.)) {
        // no increment, or b not in its direction (e.g. a = b): a single value, as given (e.g. a grid of a single
        // point, row or column), its own reference (so a range of its spec is of the same value)
        b_    = a_;
        size_ = 1;
        if (!types::is_approximately_equal<double>(inc_, 0.)) {
            shift_ = detail::shift(a_, inc_);
        }
    }
    else {
        // the values, multiples of inc from the reference, within [a, b] (none if between values)
        shift_ = detail::shift(ref, inc_);

        const auto first = shift_ + detail::adjust(a_ - shift_, inc_, true);
        const auto last  = shift_ + detail::adjust(b_ - shift_, inc_, false);

        // the last value of the first by the number of values (as a + k inc, the same of fractions of large terms, if
        // rounded)
        if ((last - first) * inc_ >= 0) {
            a_    = first;
            size_ = detail::N(inc_, first, last);
            b_    = a_ + Fraction{static_cast<Fraction::value_type>(size_ - 1)} * inc_;
        }
    }

    // no value has no increment, a single value keeps it (e.g. of a grid of a single row, as encoded)
    if (size_ == 0) {
        inc_   = {};
        shift_ = {};
    }
}


Fraction Regular::adjust(const Fraction& value, const Fraction& inc, const Fraction& ref, bool up, double precision) {
    ASSERT(inc != 0);
    ASSERT(precision >= 0.);

    const auto shift = detail::shift(ref, inc);
    return shift + detail::adjust(value - shift, inc, up, precision);
}


Regular::Implementation::Implementation(const Implementation& other, Fraction a, Fraction b, size_t size) :
    Implementation(other) {
    a_    = a;
    b_    = b;
    size_ = size;
}


Regular* Regular::Implementation::make_cropped_range(double crop_a, double crop_b) const {
    // a single value (without increment), as is if within the crop
    if (size_ <= 1) {
        const double value = a_;
        const bool outside = size_ == 1 && !(types::is_approximately_lesser_or_equal(std::min(crop_a, crop_b), value) &&
                                             types::is_approximately_lesser_or_equal(value, std::max(crop_a, crop_b)));
        return new detail::Cropped(std::make_unique<detail::Plain>(*this, a_, b_, outside ? 0 : size_));
    }

    const bool up = a_ <= b_;
    ASSERT(up ? crop_a <= crop_b : crop_a >= crop_b);

    // the values within the crop (of these values, possibly none), in the same direction
    const auto lo = std::max<double>(min(), std::min(crop_a, crop_b));
    const auto hi = std::min<double>(max(), std::max(crop_a, crop_b));

    if (auto w = detail::within(inc_, shift_, lo, hi)) {
        const auto first = w->first;
        const auto last  = w->second;
        return new detail::Cropped(std::make_unique<detail::Plain>(inc_, up ? first : last, up ? last : first, a_));
    }

    return new detail::Cropped(
        std::make_unique<detail::Plain>(*this, up ? Fraction{lo} : Fraction{hi}, up ? Fraction{hi} : Fraction{lo}, 0));
}


bool Regular::Implementation::periodic() const {
    return false;
}


bool Regular::Implementation::includesNorthPole() const {
    NOTIMP;
}


bool Regular::Implementation::includesSouthPole() const {
    NOTIMP;
}


Fraction Regular::Implementation::min() const {
    return std::min(a_, b_);
}


Fraction Regular::Implementation::max() const {
    return std::max(a_, b_);
}


const std::vector<double>& Regular::values() const {
    lock_type lock;

    return util::linspace(a(), b(), size());
}


double Regular::value(size_t i) const {
    // as util::linspace
    const auto n = size();
    if (n < 2 || n <= i || types::is_approximately_equal(a(), b())) {
        return values().at(i);
    }

    return i + 1 == n ? b() : a() + static_cast<double>(i) * ((b() - a()) / static_cast<double>(n - 1));
}


Regular::Regular(std::unique_ptr<Implementation> impl) : impl_(std::move(impl)) {
    ASSERT(impl_);
}


RegularLatitude::RegularLatitude(Fraction inc, Fraction _a, Fraction _b, Fraction ref) :
    Regular(std::make_unique<detail::RegularLatitude>(inc, _a, _b, ref)) {
    if (size() > 0 && !(SOUTH_POLE.lat() <= min() && min() <= max() && max() <= NORTH_POLE.lat())) {
        throw exception::RangeError("RegularLatitude: latitudes in [-90, 90] expected", Here());
    }
}


RegularLatitude* RegularLatitude::make_empty_range(Fraction a, Fraction b) {
    return new RegularLatitude(detail::RegularLatitude::make_empty(a, b));
}


RegularLatitude* RegularLatitude::make_cropped_range(double crop_a, double crop_b) const {
    auto* ptr = dynamic_cast<RegularLatitude*>(Regular::make_cropped_range(crop_a, crop_b));
    ASSERT(ptr != nullptr);
    return ptr;
}


RegularLongitude::RegularLongitude(Fraction inc, Fraction _a, Fraction _b, Fraction ref) :
    Regular(std::make_unique<detail::RegularLongitude>(inc, _a, _b, ref)) {}


RegularLongitude* RegularLongitude::make_empty_range(Fraction a, Fraction b) {
    return new RegularLongitude(detail::RegularLongitude::make_empty(a, b));
}


RegularLongitude* RegularLongitude::make_cropped_range(double crop_a, double crop_b) const {
    auto* ptr = dynamic_cast<RegularLongitude*>(Regular::make_cropped_range(crop_a, crop_b));
    ASSERT(ptr != nullptr);
    return ptr;
}


}  // namespace eckit::geo::range
