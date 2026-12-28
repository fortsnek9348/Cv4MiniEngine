#pragma once

#include <pybind11/pybind11.h>

// Python binding for the game's enums.
//
// The original game binds them with Boost.Python, whose enum values ARE Python ints (Boost 1.32 enum.hpp reads them with
// PyInt_AS_LONG), and the game's scripts rely on it: "3 - map.getCustomMapOption(1)", "if option:". pybind11's enum_ is a class of
// its own: pybind11::arithmetic() adds comparisons and bit operations only, and every value counts as true, also 0.
// Without the operators below, the map scripts Hub, Maze, Ring, Tectonics and Wheel abort with a TypeError.
//
// The operators below work on the plain int, so they give what the same expression gives with an int. What pybind11 supplies itself
// still differs from an int: ordering against a float truncates the float, and there is no "**", "<<" or divmod.
template<class T, class Scope>
auto bindPythonEnum(const Scope& scope, const char* name)
{
	namespace py = pybind11;

	py::enum_<T> e(scope, name, py::arithmetic()); // arithmetic is important! It affects attitude compare in trade diplo.

	static constexpr auto checked = [](PyObject* result) {
		if (!result)
			throw py::error_already_set();
		return py::reinterpret_steal<py::object>(result);
	};
	static constexpr auto toPyInt = [](T value) { return checked(PyInt_FromSsize_t(static_cast<py::ssize_t>(value))); }; // Not py::int_, which makes a Python 2 long.

#define CY_ENUM_BINARY_OP(op, fn) \
	e.def("__" op "__", [](T a, const py::object& b) { return checked(fn(toPyInt(a).ptr(), b.ptr())); }); \
	e.def("__r" op "__", [](T a, const py::object& b) { return checked(fn(b.ptr(), toPyInt(a).ptr())); });

	CY_ENUM_BINARY_OP("add", PyNumber_Add)
	CY_ENUM_BINARY_OP("sub", PyNumber_Subtract)
	CY_ENUM_BINARY_OP("mul", PyNumber_Multiply)
	CY_ENUM_BINARY_OP("div", PyNumber_Divide)
	CY_ENUM_BINARY_OP("truediv", PyNumber_TrueDivide)
	CY_ENUM_BINARY_OP("floordiv", PyNumber_FloorDivide)
	CY_ENUM_BINARY_OP("mod", PyNumber_Remainder)
#undef CY_ENUM_BINARY_OP

	e.def("__neg__", [](T a) { return checked(PyNumber_Negative(toPyInt(a).ptr())); });
	e.def("__abs__", [](T a) { return checked(PyNumber_Absolute(toPyInt(a).ptr())); });
	e.def("__float__", [](T a) { return static_cast<double>(static_cast<py::ssize_t>(a)); });
	e.def("__bool__", [](T a) { return static_cast<py::ssize_t>(a) != 0; }); // pybind11 names it __nonzero__ for Python 2.

	py::implicitly_convertible<int, T>();
	return e;
}
