// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#pragma once

#include <set>
#include <string>

#include "eckit/memory/Builder.h"


namespace eckit {
namespace geo {
namespace area {
class BoundingBox;
}
}  // namespace geo
namespace spec {
class Custom;
class Spec;
}  // namespace spec
}  // namespace eckit


namespace eckit::geo {


/**
 * @brief Figure: describe a combination of "shape" (sphere, ellipsoid, geoid) and "size" (radius, a, b, elevation)
 */
class Figure {
public:

    // -- Types

    using builder_t = BuilderT0<Figure>;
    using Spec      = spec::Spec;

    /**
     * @brief Functions of latitude [radian] for conformal projections, on an ellipsoid
     * @ref Map Projections: A Working Manual, John P. Snyder (1987)
     */
    class Conformal {
    public:

        explicit Conformal(double e) : e_(e) {}

        double m(double phi) const;
        double t(double phi) const;
        double phi(double t) const;

    private:

        const double e_;
    };

    /**
     * @brief Functions of latitude [radian] for equal-area projections, on an ellipsoid
     * @ref Map Projections: A Working Manual, John P. Snyder (1987)
     */
    class Authalic {
    public:

        explicit Authalic(double e);

        double q(double sinphi) const;
        double phi(double q) const;
        double qp() const { return qp_; }

    private:

        const double e_;
        const double qp_;  // q at the poles
    };

    /**
     * @brief Principal radii of curvature at a geodetic latitude [radian], on an ellipsoid of semi-major axis a and
     * eccentricity e (a sphere of radius a if e = 0): lengths [L] per angle [radian], along and normal to the meridian
     * @ref Map Projections: A Working Manual, John P. Snyder (1987)
     */
    class Curvature {
    public:

        Curvature(double a, double e);

        /// Meridional radius of curvature, M (to the north)
        double meridional(double phi) const;

        /// Prime vertical radius of curvature, N (to the east, the radius of the parallel is N cos(phi))
        double prime_vertical(double phi) const;

    private:

        const double a_;
        const double e2_;
    };

    // -- Constructors

    Figure() noexcept     = default;
    Figure(const Figure&) = delete;
    Figure(Figure&&)      = delete;

    explicit Figure(const Spec&);

    // -- Destructor

    virtual ~Figure() = default;

    // -- Operators

    Figure& operator=(const Figure&) = delete;
    Figure& operator=(Figure&&)      = delete;

    // -- Methods

    static std::string className() { return "figure"; }

    virtual double R() const;
    virtual double a() const;
    virtual double b() const;

    /// Surface area [L^2]
    double area() const;

    /// Surface area between parallels and meridians [L^2]
    double area(const area::BoundingBox&) const;

    [[nodiscard]] spec::Custom* spec() const;
    std::string spec_str() const;
    std::string proj_str() const;

    /// Spec on its own
    virtual void fill_spec(spec::Custom&) const;

    /// Spec as part of a projection's: nothing for the default figure
    void fill_projection_spec(spec::Custom&) const;

    bool spherical() const;
    double eccentricity() const;
    double flattening() const;

    Conformal conformal() const { return Conformal(eccentricity()); }
    Authalic authalic() const { return Authalic(eccentricity()); }
    Curvature curvature() const { return {a(), eccentricity()}; }

    virtual bool is_default() const;

private:

    // -- Friends

    friend bool operator==(const Figure& a, const Figure& b);
    friend bool operator!=(const Figure& a, const Figure& b) { return !(a == b); }
};


struct FigureFactory {
    /// Build the spec's figure, or the default one if the spec doesn't describe any
    [[nodiscard]] static Figure* build(const Figure::Spec&);

    /// Build a copy of a figure (from its spec)
    [[nodiscard]] static Figure* build(const Figure&);
    [[nodiscard]] static Figure* make_from_string(const std::string&);
    [[nodiscard]] static const Figure* make_default();

    static const std::set<std::string>& keys();
};


template <typename T>
using FigureRegisterType = ConcreteBuilderT0<Figure, T>;


}  // namespace eckit::geo
