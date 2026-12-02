#pragma once

#include <functional>

#include <facet/memory.hpp>

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] ICounter {
    int count() const;
};

struct [[= fct::spec]] IRetainable {
    fct::shared_facets<IRetainable> retain() const;
    void invoke(std::function<void(fct::borrowed_facets<IRetainable>)>) const;
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Count, count);
FACET_METHOD_NAME(Retain, retain);
FACET_METHOD_NAME(Invoke, invoke);

struct ICounter : fct::interface<ICounter, fct::method<Count, int()>> {};

struct IRetainable : fct::interface<IRetainable,
    fct::method<Retain, fct::shared_facets<IRetainable>()>,
    fct::method<Invoke, void(std::function<void(fct::borrowed_facets<IRetainable>)>)>> {};
#endif
