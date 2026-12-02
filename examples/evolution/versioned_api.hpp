#pragma once

#ifndef FACET_TEST_API_LEVEL
#define FACET_TEST_API_LEVEL 2
#endif

#if FACET_TEST_API_LEVEL >= 2
namespace facet_test_evolution {
inline constexpr auto upgrade_value = [](auto self, int delta) {
    return self->value() + delta;
};
}
#endif

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

namespace facet_test_evolution {
struct [[= fct::spec]]
      [[= fct::id("facet.tests.versioned-api")]]
      [[= fct::version(FACET_TEST_API_LEVEL)]] IRevisioned {
    int value() const;

#if FACET_TEST_API_LEVEL >= 2
    [[= fct::since(2, upgrade_value)]] int value_after_upgrade(int delta) const;
#endif
};
}
#else
#include <facet/macros.hpp>

namespace facet_test_evolution {
FACET_METHOD_NAME(Value, value);
#if FACET_TEST_API_LEVEL >= 2
FACET_METHOD_NAME(ValueAfterUpgrade, value_after_upgrade);
struct IRevisioned : fct::interface<IRevisioned,
    fct::method<Value, int()>,
    fct::method<ValueAfterUpgrade, int(int)>::since<2, upgrade_value>> {
#else
struct IRevisioned : fct::interface<IRevisioned, fct::method<Value, int()>> {
#endif
    static constexpr char id[] = "facet.tests.versioned-api";
    static constexpr fct::interface_version_t version = FACET_TEST_API_LEVEL;
};
}
#endif
