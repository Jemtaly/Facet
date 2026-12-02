#pragma once

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]]
      [[= fct::local_id]] IRoot {
    int root() const;
};

struct [[= fct::spec]]
      [[= fct::local_id]] IExtra {
    int extra() const;
};

struct [[= fct::spec]]
      [[= fct::local_id]] IAbsent {
    int absent() const;
};

template<typename T>
struct [[= fct::spec]]
      [[= fct::local_id]] ITemplate {
    T value() const;
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Root, root);
FACET_METHOD_NAME(Extra, extra);
FACET_METHOD_NAME(Absent, absent);
FACET_METHOD_NAME(Value, value);

struct IRoot : fct::interface<IRoot, fct::method<Root, int()>> {
    static constexpr char id[] = "";
};
struct IExtra : fct::interface<IExtra, fct::method<Extra, int()>> {
    static constexpr char id[] = "";
};
struct IAbsent : fct::interface<IAbsent, fct::method<Absent, int()>> {
    static constexpr char id[] = "";
};

template<class T>
struct ITemplate : fct::interface<ITemplate<T>, fct::method<Value, T()>> {
    static constexpr char id[] = "";
};
#endif
