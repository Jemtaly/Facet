#pragma once

#include <concepts>

inline constexpr auto dispatch_cents = [](auto self, double grams) -> double {
    if constexpr (requires {
        { self.get()->quote_cents_per_gram(grams) } -> std::convertible_to<double>;
    }) {
        return self.get()->quote_cents_per_gram(grams);
    } else {
        return self->quote_dollars_per_kilogram(grams / 1000) * 100;
    }
};

template<class Ret, class... Args>
inline constexpr auto invoke_callable = [](auto self, Args... args) -> Ret
    requires requires { { (*self.get())(args...) } -> std::convertible_to<Ret>; }
{
    return (*self.get())(args...);
};

template<class Signature>
struct IFunction;

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] ISelect {
    int select(int value) const;
};

struct [[= fct::spec]] IShippingQuote {
    double quote_dollars_per_kilogram(double kilograms) const;

    [[= fct::dispatch_via(dispatch_cents)]]
    double quote_cents_per_gram(double grams) const;
};

template<class Ret, class... Args>
struct [[= fct::spec]] IFunction<Ret(Args...)> {
    [[= fct::dispatch_via(invoke_callable<Ret, Args...>)]]
    Ret invoke(Args... args) const;
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Select, select);
FACET_METHOD_NAME(QuoteDollars, quote_dollars_per_kilogram);
FACET_METHOD_NAME(QuoteCents, quote_cents_per_gram);
FACET_METHOD_NAME(Invoke, invoke);

struct ISelect : fct::interface<ISelect, fct::method<Select, int(int)>> {};

struct IShippingQuote : fct::interface<IShippingQuote,
    fct::method<QuoteDollars, double(double)>,
    fct::method<QuoteCents, double(double)>::dispatch_via<dispatch_cents>> {};

template<class Ret, class... Args>
struct IFunction<Ret(Args...)> : fct::interface<IFunction<Ret(Args...)>,
    typename fct::method<Invoke, Ret(Args...)>::template dispatch_via<invoke_callable<Ret, Args...>>> {};
#endif
