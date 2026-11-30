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

FACET_METHOD(Count, count);
FACET_METHOD(Retain, retain);
FACET_METHOD(Invoke, invoke);

struct ICounter : fct::interface<ICounter, Count<int()>> {};

struct IRetainable : fct::interface<IRetainable,
    Retain<fct::shared_facets<IRetainable>()>,
    Invoke<void(std::function<void(fct::borrowed_facets<IRetainable>)>)>> {};
#endif
