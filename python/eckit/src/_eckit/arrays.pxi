# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Conversions between numpy arrays and C++ vectors of doubles, included by the modules
# using them (a cdef class isn't simply shared across extension modules)

from libcpp.vector cimport vector

import numpy as np


cdef class _Doubles:
    """Values moved from a C++ vector, exposed as a (1-d, writable) buffer, so numpy
    arrays of it aren't copies and keep it alive."""
    cdef vector[double] _values
    cdef Py_ssize_t _shape[1]
    cdef Py_ssize_t _strides[1]

    def __getbuffer__(self, Py_buffer* buffer, int flags):
        self._shape[0] = self._values.size()
        self._strides[0] = sizeof(double)

        buffer.buf = self._values.data()
        buffer.format = b"d"
        buffer.internal = NULL
        buffer.itemsize = sizeof(double)
        buffer.len = self._values.size() * sizeof(double)
        buffer.ndim = 1
        buffer.obj = self
        buffer.readonly = 0
        buffer.shape = self._shape
        buffer.strides = self._strides
        buffer.suboffsets = NULL


def _contiguous(values):
    """The values (array-like, flattened) as a contiguous float64 numpy array, not a
    copy if they are one already."""
    return np.ascontiguousarray(values, dtype=np.float64).ravel()


cdef _to_array(vector[double]& v):
    """A numpy array of the values, moved from v (left empty)."""
    if v.empty():
        return np.empty(0)

    cdef _Doubles values = _Doubles.__new__(_Doubles)
    values._values.swap(v)
    return np.asarray(values)


cdef vector[double] _to_vector(values) except *:
    """The values (array-like or scalar, flattened) as a vector (a copy)."""
    cdef const double[::1] a = _contiguous(values)
    cdef vector[double] v
    if a.shape[0] > 0:
        v.assign(&a[0], &a[0] + a.shape[0])
    return v
