# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

list(APPEND eckit_geo_srcs
    Area.cc
    Area.h
    Arrangement.cc
    Arrangement.h
    Container.h
    Exceptions.cc
    Exceptions.h
    Figure.cc
    Figure.h
    GreatCircle.cc
    GreatCircle.h
    Grid.cc
    Grid.h
    LibEcKitGeo.cc
    LibEcKitGeo.h
    Point.cc
    Point.h
    PointLonLat.cc
    PointLonLat.h
    PointLonLatH.cc
    PointLonLatH.h
    PointLonLatR.cc
    PointLonLatR.h
    PointXY.cc
    PointXY.h
    PointXYZ.cc
    PointXYZ.h
    Projection.cc
    Projection.h
    Range.cc
    Range.h
    Search.cc
    Search.h
    TangentPlane.cc
    TangentPlane.h
    Trace.cc
    Trace.h
    area/BoundingBox.cc
    area/BoundingBox.h
    area/BoundingBoxXY.cc
    area/BoundingBoxXY.h
    area/Library.cc
    area/Library.h
    area/None.cc
    area/None.h
    area/Polygon.cc
    area/Polygon.h
    area/library/GeoJSON.cc
    area/library/GeoJSON.h
    cache/Crop.cc
    cache/Crop.h
    cache/CropCache.cc
    cache/CropCache.h
    cache/Download.h
    cache/Grid.cc
    cache/Grid.h
    cache/LatitudeLongitude.cc
    cache/LatitudeLongitude.h
    cache/RecordCache.h
    cache/SearchCache.cc
    cache/SearchCache.h
    deprecated.cc
    figure/Earth.cc
    figure/Earth.h
    figure/OblateSpheroid.cc
    figure/OblateSpheroid.h
    figure/OblateSpheroidT.h
    figure/Sphere.cc
    figure/Sphere.h
    figure/SphereT.h
    figure/Sun.cc
    figure/Sun.h
    figure/UnitSphere.cc
    figure/UnitSphere.h
    grid/CubedSphere.cc
    grid/CubedSphere.h
    grid/ORCA.cc
    grid/ORCA.h
    grid/Reduced.cc
    grid/Reduced.h
    grid/Regular.cc
    grid/Regular.h
    grid/SphericalHarmonics.cc
    grid/SphericalHarmonics.h
    grid/Unstructured.cc
    grid/Unstructured.h
    grid/cubedsphere/LFRic.cc
    grid/cubedsphere/LFRic.h
    grid/reduced/HEALPix.cc
    grid/reduced/HEALPix.h
    grid/reduced/ReducedGaussian.cc
    grid/reduced/ReducedGaussian.h
    grid/reduced/ReducedLonLat.cc
    grid/reduced/ReducedLonLat.h
    grid/regular/IrregularLL.cc
    grid/regular/IrregularLL.h
    grid/regular/RegularGaussian.cc
    grid/regular/RegularGaussian.h
    grid/regular/RegularLL.cc
    grid/regular/RegularLL.h
    grid/regular/RegularXY.cc
    grid/regular/RegularXY.h
    grid/regular/SpaceView.cc
    grid/regular/SpaceView.h
    grid/unstructured/FESOM.cc
    grid/unstructured/FESOM.h
    grid/unstructured/ICON.cc
    grid/unstructured/ICON.h
    grid/unstructured/UnstructuredLLH.cc
    grid/unstructured/UnstructuredLLH.h
    order/HEALPix.cc
    order/HEALPix.h
    order/ReducedScan.cc
    order/ReducedScan.h
    order/RegularScan.cc
    order/RegularScan.h
    order/Scan.cc
    order/Scan.h
    polygon/Polygon.cc
    polygon/Polygon.h
    polygon/PolygonXY.cc
    polygon/PolygonXY.h
    projection/AlbersEqualArea.cc
    projection/AlbersEqualArea.h
    projection/Composer.cc
    projection/Composer.h
    projection/EquidistantCylindrical.cc
    projection/EquidistantCylindrical.h
    projection/LambertAzimuthalEqualArea.cc
    projection/LambertAzimuthalEqualArea.h
    projection/LambertConformalConic.cc
    projection/LambertConformalConic.h
    projection/LonLatToXYZ.cc
    projection/LonLatToXYZ.h
    projection/LonLatHToXYZ.cc
    projection/LonLatHToXYZ.h
    projection/Mercator.cc
    projection/Mercator.h
    projection/PolarStereographic.cc
    projection/PolarStereographic.h
    projection/Reverse.cc
    projection/Reverse.h
    projection/Rotation.cc
    projection/Rotation.h
    projection/SpaceView.cc
    projection/SpaceView.h
    projection/Stretch.cc
    projection/Stretch.h
    projection/ToFromXYZ.cc
    projection/ToFromXYZ.h
    projection/TransverseMercator.cc
    projection/TransverseMercator.h
    range/GaussianLatitude.cc
    range/GaussianLatitude.h
    range/Irregular.cc
    range/Irregular.h
    range/Regular.cc
    range/Regular.h
    range/RegularXY.cc
    range/RegularXY.h
    search/KDTree.cc
    search/KDTree.h
    search/KDTreeCache.cc
    search/KDTreeCache.h
    search/KDTreeMemory.cc
    search/KDTreeMemory.h
    share/Area.cc
    share/Area.h
    share/Grid.cc
    share/Grid.h
    share/Projection.cc
    share/Projection.h
    util.cc
    util.h
    util/equiangular_tangents.cc
    util/gaussian_quadrature.cc
    util/hash_vector.cc
    util/linspace.cc
    util/monotonic_crop.cc
    util/mutex.h
    util/reduced_classical_pl.cc
    util/reduced_octahedral_pl.cc
    util/reverse.cc
)

set(eckit_geo_include_dirs
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/src>
)

set(eckit_geo_libs eckit_cache eckit_codec eckit_maths eckit_spec)
set(eckit_geo_private_libs)

if(eckit_HAVE_OMP)
    list(APPEND eckit_geo_private_libs OpenMP::OpenMP_CXX)
endif()

set(eckit_GEO_SHARE_AREA "~eckit/share/eckit/geo/area.yaml")
set(eckit_GEO_SHARE_GRID
    "~eckit/share/eckit/geo/grid.yaml"
    "~eckit/share/eckit/geo/FESOM.yaml"
    "~eckit/share/eckit/geo/ICON-CH.yaml"
    "~eckit/share/eckit/geo/ICON-DWD.yaml"
    "~eckit/share/eckit/geo/ICON-MPIM.yaml"
    "~eckit/share/eckit/geo/ORCA.yaml"
    "~eckit/share/eckit/geo/hydro.yaml"
)
set(eckit_GEO_SHARE_PROJECTION "~eckit/share/eckit/geo/projection.yaml")

if(eckit_HAVE_PROJ)
    list(APPEND eckit_geo_srcs
        projection/PROJ.cc
        projection/PROJ.h
    )
    list(APPEND eckit_geo_private_libs PROJ::proj)
endif()

if(eckit_HAVE_GEO_AREA_SHAPEFILE)
    list(APPEND eckit_geo_srcs
        area/library/Shapefile.cc
        area/library/Shapefile.h
    )
    list(APPEND eckit_geo_private_libs shapelib::shp)
    list(APPEND eckit_GEO_SHARE_AREA "~eckit/share/eckit/geo/shapefile.yaml")
endif()

string(REPLACE ";" ":" eckit_GEO_SHARE_GRID "${eckit_GEO_SHARE_GRID}")
string(REPLACE ";" ":" eckit_GEO_SHARE_AREA "${eckit_GEO_SHARE_AREA}")
string(REPLACE ";" ":" eckit_GEO_SHARE_PROJECTION "${eckit_GEO_SHARE_PROJECTION}")

configure_file(eckit_geo_config.h.in eckit_geo_config.h @ONLY)

list(APPEND eckit_geo_srcs ${CMAKE_CURRENT_BINARY_DIR}/eckit_geo_config.h)
install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/eckit_geo_config.h
    DESTINATION ${INSTALL_INCLUDE_DIR}/eckit/geo
)

ecbuild_add_library(
    TARGET             eckit_geo
    TYPE               ${ECKIT_LIBRARY_TYPE}
    INSTALL_HEADERS    ALL
    HEADER_DESTINATION ${INSTALL_INCLUDE_DIR}/eckit/geo
    PUBLIC_LIBS        ${eckit_geo_libs}
    PRIVATE_LIBS       ${eckit_geo_private_libs}
    PUBLIC_INCLUDES    ${eckit_geo_include_dirs}
    SOURCES            ${eckit_geo_srcs}
)
