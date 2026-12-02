#pragma once

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] ITop {
    int top() const;
};

struct [[= fct::spec]] ILeft : ITop {
    int left() const;
};

struct [[= fct::spec]] IRight : ITop {
    int right() const;
};

struct [[= fct::spec]] IBottom
    : ILeft
    , IRight {
    int bottom() const;
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Top, top);
FACET_METHOD_NAME(Left, left);
FACET_METHOD_NAME(Right, right);
FACET_METHOD_NAME(Bottom, bottom);

struct ITop : fct::interface<ITop, fct::method<Top, int()>> {};
struct ILeft : fct::interface<ILeft, fct::extends<ITop>, fct::method<Left, int()>> {};
struct IRight : fct::interface<IRight, fct::extends<ITop>, fct::method<Right, int()>> {};
struct IBottom : fct::interface<IBottom,
    fct::extends<ILeft>, fct::extends<IRight>, fct::method<Bottom, int()>> {};
#endif
