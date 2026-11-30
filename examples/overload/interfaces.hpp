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

FACET_METHOD(Calculate, calculate);
FACET_METHOD(Send, send);
FACET_METHOD(Value, value);
FACET_METHOD(Increment, increment);

struct ICalculator : fct::interface<ICalculator, Calculate<int(int)>, Calculate<double(double)>> {};
struct ITextChannel : fct::interface<ITextChannel, Send<std::string(int)>> {};
struct IIndexChannel : fct::interface<IIndexChannel, Send<double(double)>> {};

struct ILeft : fct::interface<ILeft, Value<int()>> {};
struct IRight : fct::interface<IRight, Value<int()>> {};

struct ICounter : fct::interface<ICounter, Increment<int()>> {};
using IncrementBy = Increment<int(int)>::dispatch_via<increment_by>;
struct IAdjustableCounter : fct::interface<IAdjustableCounter, ICounter, IncrementBy> {};
#endif
