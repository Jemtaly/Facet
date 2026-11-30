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

FACET_METHOD(Name, name);
FACET_METHOD(Base, base);
FACET_METHOD(Derived, derived);
FACET_METHOD(Get, get);
FACET_METHOD(Set, set);

struct INamed : fct::interface<INamed, Name<std::string()>> {};
struct IBase : fct::interface<IBase, Base<int()>> {};
struct IDerived : fct::interface<IDerived, IBase, Derived<int()>> {};

template<class T>
struct IView : fct::interface<IView<T>, Get<T()>> {};

template<class T>
struct ICell : fct::interface<ICell<T>, IView<T>, Set<void(T)>> {};
#endif
