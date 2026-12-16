# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

ecbuild_add_library( TARGET eckit_option TYPE ${ECKIT_LIBRARY_TYPE}

    INSTALL_HEADERS LISTED

    HEADER_DESTINATION ${INSTALL_INCLUDE_DIR}/eckit/option

    SOURCES
        FactoryOption.cc
        FactoryOption.h
        MultiValueOption.cc
        MultiValueOption.h
        Option.cc
        Option.h
        Separator.cc
        Separator.h
        SimpleOption.cc
        SimpleOption.h
        Title.h
        VectorOption.cc
        VectorOption.h
        CmdArgs.cc
        CmdArgs.h
        EckitTool.cc
        EckitTool.h

    TEMPLATES
        FactoryOption.cc
        VectorOption.cc
        SimpleOption.cc

    PUBLIC_LIBS eckit )
