# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

import os
import platform
import sys

from setuptools import setup
from wheel.bdist_wheel import bdist_wheel

with open("VERSION", "r") as fVersion:
    version = fVersion.readlines()[0].strip()
install_requires = [
    "findlibs>=0.1.2",
    "numpy",
    "pyyaml",
    "requests",
]
# Set by the PyPI build (wheelmaker); other builds use an eckit installed alongside.
if os.environ.get("VERSION_SUFFIX"):
    install_requires.insert(0, f"eckitlib=={version}")


# NOTE see ci-utils/wheelmaker/buildscripts/setup_utils, we need to get the right abi compat tag
class bdist_wheel_ext(bdist_wheel):
    def get_tag(self):
        python, abi, plat = bdist_wheel.get_tag(self)  # noqa: F841
        return python, abi, f"manylinux_2_28_{platform.machine()}"


ext_kwargs = {
    "darwin": {},
    "linux": {"cmdclass": {"bdist_wheel": bdist_wheel_ext}},
}

setup(
    version=version,
    packages=["eckit"],
    package_data={
        "": ["*.so"],
    },
    has_ext_modules=lambda: True,
    install_requires=install_requires,
    **ext_kwargs[sys.platform],
)
