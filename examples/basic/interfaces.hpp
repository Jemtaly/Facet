#pragma once

#include <string>

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] INamed {
    std::string name() const;
};

struct [[= fct::spec]] IBase {
    int base() const;
};

struct [[= fct::spec]] IDerived : IBase {
    int derived() const;
};

template<class T>
struct [[= fct::spec]] IView {
    T get() const;
};

template<class T>
struct [[= fct::spec]] ICell : IView<T> {
    void set(T value);
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Name, name);
FACET_METHOD_NAME(Base, base);
FACET_METHOD_NAME(Derived, derived);
FACET_METHOD_NAME(Get, get);
FACET_METHOD_NAME(Set, set);

struct INamed : fct::interface<INamed, fct::method<Name, std::string()>> {};
struct IBase : fct::interface<IBase, fct::method<Base, int()>> {};
struct IDerived : fct::interface<IDerived, fct::extends<IBase>, fct::method<Derived, int()>> {};

template<class T>
struct IView : fct::interface<IView<T>, fct::method<Get, T()>> {};

template<class T>
struct ICell : fct::interface<ICell<T>, fct::extends<IView<T>>, fct::method<Set, void(T)>> {};
#endif
