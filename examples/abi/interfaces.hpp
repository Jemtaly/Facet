#pragma once

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

namespace facet_test_abi {
struct [[= fct::spec]]
      [[= fct::id("facet.tests.abi.root")]] IRoot {
    int root_value() const;
};

struct [[= fct::spec]]
      [[= fct::id("facet.tests.abi.extra")]] IExtra {
    int extra_value() const;
};

struct [[= fct::spec]]
      [[= fct::id("facet.tests.abi.absent")]] IAbsent {
    int absent_value() const;
};
}
#else
#include <facet/macros.hpp>

namespace facet_test_abi {
FACET_METHOD_NAME(RootValue, root_value);
FACET_METHOD_NAME(ExtraValue, extra_value);
FACET_METHOD_NAME(AbsentValue, absent_value);

struct IRoot : fct::interface<IRoot, fct::method<RootValue, int()>> {
    static constexpr char id[] = "facet.tests.abi.root";
};
struct IExtra : fct::interface<IExtra, fct::method<ExtraValue, int()>> {
    static constexpr char id[] = "facet.tests.abi.extra";
};
struct IAbsent : fct::interface<IAbsent, fct::method<AbsentValue, int()>> {
    static constexpr char id[] = "facet.tests.abi.absent";
};
}
#endif
