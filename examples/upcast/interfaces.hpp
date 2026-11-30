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

FACET_METHOD(Top, top);
FACET_METHOD(Left, left);
FACET_METHOD(Right, right);
FACET_METHOD(Bottom, bottom);

struct ITop : fct::interface<ITop, Top<int()>> {};
struct ILeft : fct::interface<ILeft, ITop, Left<int()>> {};
struct IRight : fct::interface<IRight, ITop, Right<int()>> {};
struct IBottom : fct::interface<IBottom, ILeft, IRight, Bottom<int()>> {};
#endif
