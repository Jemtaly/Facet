#pragma once

#include <concepts>
#include <typeinfo>
#include <utility>

struct IManualBase {};

#ifdef FACET_EXAMPLE_REFLECTION
#include <facet/reflection.hpp>

struct [[= fct::spec]] IRoot {
    int root() const;
};

struct [[= fct::spec]] [[= fct::id("facet.tests.manual.derived")]] IDerived : IManualBase {
    int derived();
};
#else
#include <facet/macros.hpp>

FACET_METHOD_NAME(Root, root);
FACET_METHOD_NAME(DerivedMethod, derived);

struct IRoot : fct::interface<IRoot, fct::method<Root, int()>> {};
struct IDerived : fct::interface<IDerived, fct::extends<IManualBase>, fct::method<DerivedMethod, int()>> {
    static constexpr char id[] = "facet.tests.manual.derived";
};
#endif

namespace manual_names {
// An unnamed forwarder keeps its class name out of facade member lookup.
struct root_value_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) root_value(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct read_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) read(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct count_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) count(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct base_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) base(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct value_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) value(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct bind_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) bind(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};

struct type_name {
    template<class Slot>
    struct bind_def {
        using type = struct {
            template<class... Args>
                requires std::invocable<Slot, Args...>
            decltype(auto) type(Args &&...args) const {
                return Slot(this)(std::forward<Args>(args)...);
            }
        };
    };

    template<class Slot>
    using bind = typename bind_def<Slot>::type;
};
}

struct IManualRoot;
struct IManualReader;
struct IManualCounter;

struct RootDispatch {
    int (*root_value)(void *);
};

struct ReaderDispatch {
    int (*read)(void *);
};

struct CounterDispatch {
    int (*count)(void *);
};

namespace fct {
template<>
struct interface_id<IManualRoot> {
    static constexpr interface_id_t value = "facet.tests.manual.root";
};

template<>
struct interface_id<IManualReader> {
    static constexpr interface_id_t value = "facet.tests.manual.reader";
};

template<>
struct interface_id<IManualCounter> {
    static constexpr interface_id_t value = "facet.tests.manual.counter";
};

template<>
struct vtable<IManualRoot> {
    struct type {
        RootDispatch const *self;
    };
};

template<>
struct direct_bases<IManualRoot> {
    using type = type_list<>;
};

template<>
struct direct_methods<IManualRoot> {
    using type = type_list<
        direct_method<manual_names::root_value_name, [](facets<IManualRoot> handle) {
            return handle.template vtable_at<0>()->self->root_value(handle.get());
        }>>;
};

template<class Impl>
struct vtable_for<Impl, IManualRoot> {
    static int root_value(void *data) {
        return static_cast<Impl *>(data)->value;
    }

    static constexpr RootDispatch dispatch{
        .root_value = root_value,
    };
    static constexpr vtable_t<IManualRoot> table{
        .self = &dispatch,
    };
    static constexpr vtable_t<IManualRoot> const *value = &table;
};

template<>
struct vtable<IManualReader> {
    struct type {
        ReaderDispatch const *self;
        vtable_t<IManualRoot> root;
    };
};

template<>
struct direct_bases<IManualReader> {
    using type = type_list<
        direct_base<IManualRoot, [](vtable_t<IManualReader> const *table) {
            return &table->root;
        }>>;
};

template<>
struct direct_methods<IManualReader> {
    using type = type_list<
        direct_method<manual_names::read_name, [](facets<IManualReader> handle) {
            return handle.template vtable_at<0>()->self->read(handle.get());
        }>>;
};

template<class Impl>
struct vtable_for<Impl, IManualReader> {
    static int read(void *data) {
        return static_cast<Impl *>(data)->value;
    }

    static constexpr ReaderDispatch dispatch{
        .read = read,
    };
    static constexpr vtable_t<IManualReader> table{
        .self = &dispatch,
        .root = vtable_for<Impl, IManualRoot>::table,
    };
    static constexpr vtable_t<IManualReader> const *value = &table;
};

template<>
struct vtable<IManualCounter> {
    struct type {
        CounterDispatch const *self;
        vtable_t<IManualReader> reader;
    };
};

template<>
struct direct_bases<IManualCounter> {
    using type = type_list<
        direct_base<IManualReader, [](vtable_t<IManualCounter> const *table) {
            return &table->reader;
        }>>;
};

template<>
struct direct_methods<IManualCounter> {
    using type = type_list<
        direct_method<manual_names::count_name, [](facets<IManualCounter> handle) {
            return handle.template vtable_at<0>()->self->count(handle.get());
        }>>;
};

template<class Impl>
struct vtable_for<Impl, IManualCounter> {
    static int count(void *data) {
        return static_cast<Impl *>(data)->value;
    }

    static constexpr CounterDispatch dispatch{
        .count = count,
    };
    static constexpr vtable_t<IManualCounter> table{
        .self = &dispatch,
        .reader = vtable_for<Impl, IManualReader>::table,
    };
    static constexpr vtable_t<IManualCounter> const *value = &table;
};
}

namespace fct {
template<>
struct interface_id<IManualBase> {
    static constexpr interface_id_t value = "facet.tests.manual.base";
};

template<>
struct vtable<IManualBase> {
    struct type {
        vtable_t<IRoot> const *root;
        int (*base)(void *data);
    };
};

template<>
struct direct_methods<IManualBase> {
    using type = type_list<
        direct_method<manual_names::base_name, [](facets<IManualBase> handle) {
            return handle.template vtable_at<0>()->base(handle.get());
        }>>;
};

template<>
struct direct_bases<IManualBase> {
    using type = type_list<
        direct_base<IRoot, [](vtable_t<IManualBase> const *table) {
            return table->root;
        }>>;
};

template<class Impl>
struct vtable_for<Impl, IManualBase> {
    static int base(void *data) {
        return static_cast<Impl *>(data)->base();
    }

    static constexpr vtable_t<IManualBase> table{
        .root = vtable_for_v<Impl, IRoot>,
        .base = base,
    };
    static constexpr vtable_t<IManualBase> const *value = &table;
};
}

template<class T>
struct IManualValue;

namespace fct {
template<class T>
struct interface_id<IManualValue<T>> {
    static constexpr char value[] = "";
};

template<class T>
struct vtable<IManualValue<T>> {
    struct type {
        T (*value)(void *);
        void (*bind)(void *, T);
        std::type_info const &(*model_type)();
    };
};

template<class T>
struct direct_bases<IManualValue<T>> {
    using type = type_list<>;
};

template<class T>
struct direct_methods<IManualValue<T>> {
    using type = type_list<
        direct_method<manual_names::value_name, [](facets<IManualValue<T>> handle) {
            return handle.template vtable_at<0>()->value(handle.get());
        }>,
        direct_method<manual_names::bind_name, [](facets<IManualValue<T>> handle, T value) {
            handle.template vtable_at<0>()->bind(handle.get(), std::move(value));
        }>,
        direct_method<manual_names::type_name, [](facets<IManualValue<T>> handle) -> std::type_info const & {
            return handle.template vtable_at<0>()->model_type();
        }>>;
};

template<class Impl, class T>
struct vtable_for<Impl, IManualValue<T>> {
    static T invoke(void *data) {
        return static_cast<Impl *>(data)->value;
    }

    static constexpr vtable_t<IManualValue<T>> table{
        .value = invoke,
        .bind = [](void *data, T value) { static_cast<Impl *>(data)->value = std::move(value); },
        .model_type = []() -> std::type_info const & { return typeid(Impl); },
    };
    static constexpr vtable_t<IManualValue<T>> const *value = &table;
};
}
