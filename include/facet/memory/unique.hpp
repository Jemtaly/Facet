#pragma once

#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

#include <facet/core.hpp>

// ============================================================================
// Unique ownership wrappers
// ============================================================================

namespace fct {
namespace detail {
struct unique_control {
    void (*destroy)(unique_control *) noexcept;
};

inline void release(unique_control *control) noexcept {
    if (control != nullptr) {
        control->destroy(control);
    }
}

template<class Impl>
struct unique_control_for_def {
    struct type : unique_control {
        Impl impl;

        template<class... Args>
        explicit type(Args &&...args) noexcept : unique_control{.destroy = destroy}, impl(std::forward<Args>(args)...) {}

        static void destroy(unique_control *control) noexcept {
            delete static_cast<type *>(control);
        }

        Impl *get_impl() noexcept {
            return &impl;
        }
    };
};

template<class Impl>
using unique_control_for = typename unique_control_for_def<Impl>::type;
}

template<class Impl, class... Faces>
struct unique_typed_facets;

template<class... Faces>
using unique_facets = unique_typed_facets<void, Faces...>;

using unique_opaque = unique_facets<>;

template<class Impl, class... Faces>
struct unique_typed_facets {
    using handle_type = typed_facets<Impl, Faces...>;

    handle_type handle_;
    detail::unique_control *control_ = nullptr;

    constexpr unique_typed_facets() noexcept = default;

    unique_typed_facets(handle_type handle, detail::unique_control *control) noexcept : handle_(handle), control_(control) {}

    unique_typed_facets(unique_typed_facets const &) = delete;

    unique_typed_facets(unique_typed_facets &&other) noexcept : handle_(other.handle_), control_(std::exchange(other.control_, nullptr)) {}

    template<class Base, class... Tos>
        requires(std::is_constructible_v<typed_facets<Base, Tos...>, handle_type> && !std::is_same_v<unique_typed_facets<Base, Tos...>, unique_typed_facets>)
    explicit(!std::is_convertible_v<handle_type, typed_facets<Base, Tos...>>)
    operator unique_typed_facets<Base, Tos...>() && noexcept {
        return unique_typed_facets<Base, Tos...>(typed_facets<Base, Tos...>(handle_), std::exchange(control_, nullptr));
    }

    ~unique_typed_facets() {
        detail::release(control_);
    }

    void swap(unique_typed_facets &other) noexcept {
        std::swap(handle_, other.handle_);
        std::swap(control_, other.control_);
    }

    unique_typed_facets &operator=(unique_typed_facets other) noexcept {
        swap(other);
        return *this;
    }

    auto handle() const noexcept {
        return handle_;
    }

    auto *get() const noexcept {
        return handle_.get();
    }

    template<std::size_t K>
    auto const *vtable_at() const noexcept {
        return handle_.template vtable_at<K>();
    }

    explicit operator bool() const noexcept {
        return static_cast<bool>(handle_) && control_ != nullptr;
    }

    auto &operator*() const noexcept {
        return *handle_;
    }

    auto *operator->() const noexcept {
        return handle_.operator->();
    }

    template<class Face>
    auto *as() const noexcept {
        return handle_.template as<Face>();
    }
};

template<class Impl, class... Faces, class... Args>
auto make_unique(Args &&...args) {
    auto *control = new detail::unique_control_for<Impl>(std::forward<Args>(args)...);
    return unique_typed_facets<Impl, Faces...>(as_facets<Faces...>(control->get_impl()), control);
}
}
