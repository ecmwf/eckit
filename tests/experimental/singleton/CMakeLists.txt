# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

ecbuild_append_to_rpath( "./" )

ecbuild_add_library( TARGET      eckit_test_experimental_singleton_factory  TYPE ${ECKIT_LIBRARY_TYPE}
                     NOINSTALL
                     SOURCES     TestFactory.cc TestFactory.h
                     PUBLIC_LIBS eckit )

ecbuild_add_library( TARGET      eckit_test_experimental_singleton_builder1  TYPE ${ECKIT_LIBRARY_TYPE}
                     NOINSTALL
                     SOURCES     TestBuilder1.cc
                     PUBLIC_LIBS eckit_test_experimental_singleton_factory )

ecbuild_add_library( TARGET      eckit_test_experimental_singleton_builder2  TYPE ${ECKIT_LIBRARY_TYPE}
                     NOINSTALL
                     SOURCES     TestBuilder2.cc
                     PUBLIC_LIBS eckit_test_experimental_singleton_factory )

ecbuild_add_test( TARGET      eckit_test_experimental_singleton_singleton
                  SOURCES     test_singleton.cc
                  LIBS        eckit_test_experimental_singleton_builder1 eckit_test_experimental_singleton_builder2 )
