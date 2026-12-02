#pragma once

#include <string>

inline constexpr auto increment_by = [](auto self, int step) {
    return self.get()->add(step);
};

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] ICalculator {
    int calculate(int value) const;
    double calculate(double value) const;
};

struct [[= fct::spec]] ITextChannel {
    std::string send(int index) const;
};

struct [[= fct::spec]] IIndexChannel {
    double send(double index) const;
};

struct [[= fct::spec]] ILeft {
    int value() const;
};

struct [[= fct::spec]] IRight {
    int value() const;
};

struct [[= fct::spec]] ICounter {
    int increment();
};

struct [[= fct::spec]] IAdjustableCounter : ICounter {
    [[= fct::dispatch_via(increment_by)]]
    int increment(int step);
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Calculate, calculate);
FACET_METHOD_NAME(Send, send);
FACET_METHOD_NAME(Value, value);
FACET_METHOD_NAME(Increment, increment);

struct ICalculator : fct::interface<ICalculator,
    fct::method<Calculate, int(int)>,
    fct::method<Calculate, double(double)>> {};
struct ITextChannel : fct::interface<ITextChannel, fct::method<Send, std::string(int)>> {};
struct IIndexChannel : fct::interface<IIndexChannel, fct::method<Send, double(double)>> {};

struct ILeft : fct::interface<ILeft, fct::method<Value, int()>> {};
struct IRight : fct::interface<IRight, fct::method<Value, int()>> {};

struct ICounter : fct::interface<ICounter, fct::method<Increment, int()>> {};
struct IAdjustableCounter : fct::interface<IAdjustableCounter,
    fct::extends<ICounter>,
    fct::method<Increment, int(int)>::dispatch_via<increment_by>> {};
#endif
