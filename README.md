# Facet

**Non-intrusive, declarative type erasure for C++20 and C++26.**

Facet (namespace `fct`) is a header-only library that exposes ordinary objects through declarative interfaces. You can describe an interface with the core protocol, the declarations in `<facet/macros.hpp>`, or C++26 static reflection. Any type with matching operations can then be adapted into a small type-erased handle. The implementation doesn't inherit from the interface, doesn't declare `virtual` functions and doesn't need to know the interface exists.

At compile time, Facet generates function tables, dispatch thunks, inheritance links, runtime-query metadata and call-site facades from the selected declaration path. Because interface declarations and implementation types are kept separate, their authors can evolve them independently.

```cpp
struct [[=fct::spec]] INamed {
    std::string name() const;
};

struct Dog {
    std::string name() const {
        return "Rex";
    }
};

Dog dog;
fct::facets<INamed> named = fct::as_facets<INamed>(&dog);
assert(named->name() == "Rex");
```

---

## Table of contents

- [Facet](#facet)
  - [Table of contents](#table-of-contents)
  - [1. Highlights](#1-highlights)
  - [2. Requirements](#2-requirements)
  - [3. Installation](#3-installation)
  - [4. Quick start](#4-quick-start)
  - [5. Core concepts](#5-core-concepts)
  - [6. User guide](#6-user-guide)
    - [6.1 Declaring interfaces](#61-declaring-interfaces)
    - [6.2 Binding implementations](#62-binding-implementations)
    - [6.3 Calling methods](#63-calling-methods)
    - [6.4 Implementation lookup rules](#64-implementation-lookup-rules)
    - [6.5 Custom dispatchers](#65-custom-dispatchers)
    - [6.6 Interface templates](#66-interface-templates)
    - [6.7 Interface inheritance and upcasts](#67-interface-inheritance-and-upcasts)
    - [6.8 Interface identity and runtime queries](#68-interface-identity-and-runtime-queries)
      - [6.8.1 Choosing an id](#681-choosing-an-id)
      - [6.8.2 Query semantics](#682-query-semantics)
    - [6.9 Crossing binary boundaries](#69-crossing-binary-boundaries)
    - [6.10 Interface evolution and versioning](#610-interface-evolution-and-versioning)
    - [6.11 Manually defined interfaces](#611-manually-defined-interfaces)
    - [6.12 Macro-defined interfaces](#612-macro-defined-interfaces)
    - [6.13 Ownership: unique, shared and borrowed handles](#613-ownership-unique-shared-and-borrowed-handles)
      - [6.13.1 Shared from self](#6131-shared-from-self)
  - [7. API reference](#7-api-reference)
    - [7.1 `<facet.hpp>`](#71-facethpp)
      - [7.1.1 Handles](#711-handles)
      - [7.1.2 Handle members](#712-handle-members)
      - [7.1.3 Interface protocol and facades](#713-interface-protocol-and-facades)
      - [7.1.4 Cast customization points](#714-cast-customization-points)
      - [7.1.5 Utilities](#715-utilities)
    - [7.2 `<facet/reflection.hpp>`](#72-facetreflectionhpp)
      - [7.2.1 Spec annotations](#721-spec-annotations)
      - [7.2.2 Generated protocol](#722-generated-protocol)
    - [7.3 `<facet/macros.hpp>`](#73-facetmacroshpp)
    - [7.4 `<facet/memory.hpp>`](#74-facetmemoryhpp)
      - [7.4.1 Wrappers](#741-wrappers)
      - [7.4.2 Factories and shared from self](#742-factories-and-shared-from-self)
  - [8. Design and implementation](#8-design-and-implementation)
    - [8.1 Handle layout](#81-handle-layout)
    - [8.2 Interface protocol](#82-interface-protocol)
    - [8.3 Generated vtables](#83-generated-vtables)
    - [8.4 Implementation lookup](#84-implementation-lookup)
    - [8.5 Facades](#85-facades)
    - [8.6 Upcasts](#86-upcasts)
    - [8.7 Queries and type information](#87-queries-and-type-information)
    - [8.8 Ownership control blocks](#88-ownership-control-blocks)
  - [9. Examples and verification](#9-examples-and-verification)
  - [10. License](#10-license)

---

## 1. Highlights

- **Non-intrusive.** Any type whose public member functions or static functions match an interface implements it. You don't need a base class, `virtual` functions, registration or annotations on the implementation.
- **Interfaces are plain declarations.** Write an annotated `struct` whose methods are declared but never defined.
- **Multiple interfaces per handle.** `fct::facets<IA, IB>` carries one function table per interface. Calls through `->` use normal overload resolution across all of them.
- **Interface inheritance.** Transitive, multiple and diamond inheritance are supported, with implicit upcasts checked at compile time.
- **Runtime cross-casts.** Interfaces identified with `[[=fct::id("...")]]` or `[[=fct::local_id]]` can be looked up at runtime from any handle to the same object, including a fully opaque `fct::opaque`.
- **Configurable dispatch.** Reflection declarations use defined exact and compatible matching. Macro declarations use static-first lookup followed by member lookup. Both forms support per-method custom dispatchers.
- **ABI-oriented layout.** Handles and function tables are simple, trivially copyable structures of pointers that can be passed across shared-library boundaries.
- **Interface evolution.** `[[=fct::version(n)]]` and `[[=fct::since(n, fallback)]]` let newer clients safely use objects built against older interface revisions.
- **Optional ownership wrappers.** `unique_facets`, `shared_facets` (atomic reference counting) and `borrowed_facets` are available, along with `enable_shared_from_self`.
- **C++20 core.** Handles, conversions, facades and the protocol primitives are available without `<meta>` or compiler reflection support.
- **Macro declarations.** `FACET_METHOD_NAME` and `fct::interface` cover hand-written interfaces while keeping vtable generation and facade composition in the library.
- **Open protocol.** Core protocol specializations can be used when a custom vtable layout or dispatch path is required, and they combine with macro and reflected interfaces.
- **Header-only, with no build-system or binary dependencies.**

---

## 2. Requirements

Facet's core and macro declarations require C++20. The reflection header and reflected examples require C++26 language and library support. Choosing a C++23 or C++26 language mode is not enough by itself. The compiler and standard library must actually implement the following for the reflection path:

| Feature | Paper |
| --- | --- |
| Static reflection (`<meta>`, `^^`, `[:...:]`, `std::meta::*`) | P2996 |
| Annotations for reflection (`[[=expr]]`) | P3394 |
| Function parameter reflection | P3096 |
| `std::define_static_array` | P3491 |
| Expansion statements (`template for`) | P1306 |
| `consteval` blocks | P2996 / P3289 |
| Pack indexing (`Ts...[N]`) | P2662 |
| Placeholder variables named `_` | P2169 |

**Compiler for reflection:** should have C++26 static reflection support, such as GCC 16.1 or newer, invoked with `-std=c++26 -freflection`.

**Standard library:** the core needs C++20 library support and `std::atomic_ref`. The reflection path also needs `<meta>`, `std::define_static_array` and the reflection-era ranges facilities.

---

## 3. Installation

Facet is header-only. Add the [`include/`](./include/) directory to your compiler's include paths.

| Header | Purpose |
| --- | --- |
| [`<facet.hpp>`](./include/facet.hpp) | Aggregate header for the core and memory APIs, with optional interface headers |
| [`<facet/core.hpp>`](./include/facet/core.hpp) | Core handles, protocol primitives, facades, conversions and runtime queries |
| [`<facet/macros.hpp>`](./include/facet/macros.hpp) | `FACET_METHOD_NAME` and `fct::interface` declarations for hand-written interfaces |
| [`<facet/reflection.hpp>`](./include/facet/reflection.hpp) | Reflection-generated protocol from `[[=fct::spec]]` interfaces, plus reflection annotations and ids |
| [`<facet/memory.hpp>`](./include/facet/memory.hpp) | Memory-management aggregate header |
| [`<facet/memory/unique.hpp>`](./include/facet/memory/unique.hpp) | Unique ownership wrappers and factories |
| [`<facet/memory/shared.hpp>`](./include/facet/memory/shared.hpp) | Shared and borrowed ownership wrappers and factories |

`<facet.hpp>` includes the core and memory APIs. Define `FACET_ENABLE_MACROS` or `FACET_ENABLE_REFLECTION` to `1` before including it to enable the corresponding interface declarations. You can also include either interface header directly.

Compile a program that uses the core protocol or macro declarations with a C++20 compiler:

```sh
g++ -std=c++20 -Iinclude your_macro_program.cpp -o your_macro_program
```

Compile a reflected translation unit with a C++26 compiler:

```sh
g++-16 -std=c++26 -freflection -Iinclude main.cpp -o main
```

A minimal CMake integration might look like this:

```cmake
add_library(facet INTERFACE)
target_include_directories(facet INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(facet INTERFACE cxx_std_20)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE facet)

# Required by targets that include <facet/reflection.hpp>.
target_compile_features(my_app PRIVATE cxx_std_26)
target_compile_options(my_app PRIVATE -freflection)
```

---

## 4. Quick start

```cpp
#include <cassert>
#include <string>

#define FACET_ENABLE_REFLECTION 1
#include <facet.hpp>

// 1. Declare an interface. Methods are declared only, never defined.
struct [[=fct::spec]] IShape {
    double area() const;
    std::string name() const;
};

// 2. Write implementations. No base class and no virtual functions.
struct Square {
    double side;

    double area() const {
        return side * side;
    }

    std::string name() const {
        return "square";
    }
};

struct Circle {
    double radius;

    double area() const {
        return 3.14159 * radius * radius;
    }

    std::string name() const {
        return "circle";
    }
};

// 3. Consume the interface through a type-erased, non-owning handle.
double describe(fct::facets<IShape> shape) {
    return shape->area();
}

int main() {
    Square square{2.0};
    Circle circle{1.0};

    assert(describe(fct::as_facets<IShape>(&square)) == 4.0);
    assert(describe(fct::as_facets<IShape>(&circle)) > 3.0);

    // Whether a type implements an interface is checked at compile time.
    static_assert(fct::has_vtable_for<Square, IShape>);
    static_assert(!fct::has_vtable_for<int, IShape>);
}
```

---

## 5. Core concepts

| Term | Meaning |
| --- | --- |
| **Interface** (*Face*) | A type that describes a set of methods and satisfies the [interface protocol](#82-interface-protocol). |
| **Specification** (*Spec*) | A class type annotated with `[[=fct::spec]]`. Reflection generates its interface protocol implementation from its declared methods and bases. |
| **Implementation** (*Impl*) | A concrete type whose members satisfy an interface. |
| **Function table** (*VTable*) | A static, constant structure of function pointers, generated for each `(Impl, Face)` pair. |
| **Handle** (*Facets*) | A non-owning fat pointer holding an object pointer, a type-information pointer, and one vtable pointer per interface. |
| **Facade** | The object returned by `handle->` / `*handle`. It has one callable member per method name. |
| **Upcast** | A compile-time conversion from an interface to one of its direct or indirect bases. It is implicit. |
| **Query** | A runtime lookup of an interface by its id through the object's type information. It is explicit and may fail. |

---

## 6. User guide

### 6.1 Declaring interfaces

An interface spec is a class type annotated with `fct::spec`. Types without the annotation don't get the generated protocol.

```cpp
struct [[=fct::spec]] ICounter {
    int count() const;
    void increment();
};
```

Rules for spec types:

- Only **non-static, non-template member functions** are allowed. Operators and conversion functions are not. Special member functions are ignored.
- Anything else, such as data members, nested types or static members, is rejected at compile time with the message `facet: interface spec contains invalid member function`.
- Methods are never defined. Only their name, return type and parameter types matter. Cv/ref qualifiers and `noexcept` on the method are not part of the generated function-pointer type.
- Methods with the same name are allowed. Each overload gets its own slot.
- Base classes of the spec become interface bases (see [Section 6.7](#67-interface-inheritance-and-upcasts)).

You can customize a spec with annotations:

| Annotation | Applies to | Effect | Guide |
| --- | --- | --- | --- |
| `[[=fct::id("id")]]` | Interface | Gives the interface a globally comparable id | [Section 6.8](#68-interface-identity-and-runtime-queries) |
| `[[=fct::local_id]]` | Interface | Gives the interface an id that's valid only within its translation unit | [Section 6.8](#68-interface-identity-and-runtime-queries) |
| `[[=fct::version(n)]]` | Interface | Sets the revision number stored in generated vtables (default 0) | [Section 6.10](#610-interface-evolution-and-versioning) |
| `[[=fct::since(n, fallback)]]` | Method | Marks the method as added in revision `n`, with a fallback for older tables | [Section 6.10](#610-interface-evolution-and-versioning) |
| `[[=fct::dispatch_via(f)]]` | Method | Replaces the automatic implementation lookup for this method | [Section 6.5](#65-custom-dispatchers) |

### 6.2 Binding implementations

`fct::as_facets<Faces...>(Impl* p)` creates a handle to an existing object:

```cpp
struct Counter {
    int value = 0;

    int count() const {
        return value;
    }

    void increment() {
        ++value;
    }
};

Counter counter{42};
auto typed = fct::as_facets<ICounter>(&counter); // typed_facets<Counter, ICounter>
Counter* raw = typed.get(); // still typed: Counter*
fct::facets<ICounter> erased = typed; // implicit: Impl -> void

assert(erased);
assert(erased->count() == 42);
erased->increment();
assert(erased->count() == 43);
```

- The result is a `typed_facets<Impl, Faces...>`. The concrete type stays known until you convert to `facets<...>`.
- `as_facets` compiles only if `fct::has_vtable_for<Impl, Face>` holds for every listed interface. You can check this yourself with `static_assert(fct::has_vtable_for<Counter, ICounter>);`.
- The interfaces listed in `as_facets` also decide what the object can later be **queried** for (see [Section 6.8](#68-interface-identity-and-runtime-queries)).
- Handles are **non-owning**, nullable and trivially copyable. The object must outlive every handle that refers to it. For ownership, see [Section 6.13](#613-ownership-unique-shared-and-borrowed-handles).
- A default-constructed handle is null. `explicit operator bool` returns `true` only when the object pointer and every vtable pointer are non-null.

One handle can expose several independent interfaces:

```cpp
struct [[=fct::spec]] ICountable {
    int count() const;
};

struct [[=fct::spec]] IResettable {
    void reset();
};

auto both = fct::as_facets<ICountable, IResettable>(&counter);
assert(both->count() == 42);
both->reset();
```

### 6.3 Calling methods

`handle->method(args...)` calls through the vtable. Every method name from every interface in the handle, including inherited bases, is available. Normal overload resolution picks among same-named methods:

```cpp
struct [[=fct::spec]] ICalculator {
    int calculate(int value) const;
    double calculate(double value) const;
};

struct Calculator {
    int calculate(int v) const {
        return v * 3;
    }

    double calculate(double v) const {
        return v * 2.5;
    }
};

Calculator calc;
auto h = fct::as_facets<ICalculator>(&calc);
assert(h->calculate(2) == 6);
assert(h->calculate(2.0) == 5.0);
```

Overloading also works **across** interfaces in the same handle:

```cpp
struct [[=fct::spec]] ITextChannel {
    std::string send(int index) const;
};

struct [[=fct::spec]] IIndexChannel {
    double send(double index) const;
};

auto h = fct::as_facets<ITextChannel, IIndexChannel>(&channel);
h->send(2); // ITextChannel::send
h->send(2.0); // IIndexChannel::send
```

If two interfaces declare methods with the **same signature**, a call through `->` is ambiguous. Use `as<Face>()` to choose the interface explicitly:

```cpp
struct [[=fct::spec]] ILeft {
    int value() const;
};

struct [[=fct::spec]] IRight {
    int value() const;
};

auto h = fct::as_facets<ILeft, IRight>(&model);
h.as<ILeft>()->value();
h.as<IRight>()->value();
```

`as<Face>()` exposes only the methods declared **directly** in `Face`, not inherited ones. `Face` must be one of the handle's interfaces or a base that can be reached from one at compile time.

### 6.4 Implementation lookup rules

For each method of a spec interface `Face`, Facet searches `Impl` and its **public bases** (recursively, without duplicates) for **public** functions with the same name. It considers two kinds of candidates:

| Kind | Called as | Exact if |
| --- | --- | --- |
| **Static Member Function** | `Impl::name(typed_facets<Impl, Face> self, args...)` | The first parameter is exactly `typed_facets<Impl, Face>` and the remaining parameter types are identical to the method's |
| **Non-Static Member Function** | `self.get()->name(args...)` | Parameter types are identical to the method's |

A candidate is usable when the call is well-formed and its result converts to the method's return type. The first usable candidate is chosen in this order:

1. An exact static member function
2. An exact non-static member function
3. A compatible (usable but not exact) static member function
4. A compatible non-static member function

So an exact static member function beats an exact non-static member function, and an exact non-static member function beats a merely compatible static member function. If no candidate is usable, `has_vtable_for<Impl, Face>` is `false` and `as_facets` fails to compile. A `[[=fct::dispatch_via(f)]]` annotation skips this search entirely.

```cpp
struct [[=fct::spec]] ISelect {
    int select(int value) const;
};

struct ExactStaticWins {
    int select(int v) const {
        return v + 10;
    }

    static int select(fct::typed_facets<ExactStaticWins, ISelect>, int v) {
        return v + 20;
    } // chosen
};

struct ExactMemberWins {
    int select(int v) const {
        return v + 30;
    } // chosen: exact beats compatible

    static int select(fct::typed_facets<ExactMemberWins, ISelect>, double v) {
        return int(v) + 40;
    }
};
```

Ordinary non-static member functions are the usual way to implement an interface. Static member functions are useful in three situations:

- **Calling other interface methods** through `self->...`.
- **Behavior that depends on the requested interface.** The interface is part of the `self` type, which resolves conflicts like the `ILeft`/`IRight` case above:

  ```cpp
  struct ConflictModel {
      static int value(fct::typed_facets<ConflictModel, ILeft>) {
          return 1;
      }

      static int value(fct::typed_facets<ConflictModel, IRight>) {
          return 2;
      }
  };
  ```

- **Access to the handle itself**, for example to return `fct::shared_from(self)` (see [Section 6.13](#613-ownership-unique-shared-and-borrowed-handles)).

> **Const-correctness:** non-static member candidates are called through a non-const `Impl*`. A `const` qualifier on the spec method is not enforced on the implementation.

### 6.5 Custom dispatchers

`[[=fct::dispatch_via(f)]]` replaces the lookup for one method. `f` is called as `f(typed_facets<Impl, Face> self, args...)`, usually as a generic lambda, and its result must convert to the method's return type. You can use it to supply defaults, write adapters or rename operations:

```cpp
struct [[=fct::spec]] IShippingQuote {
    double quote_dollars_per_kilogram(double kg) const;

    [[=fct::dispatch_via([](auto self, double grams) -> double {
        if constexpr (requires {
            { self.get()->quote_cents_per_gram(grams) } -> std::convertible_to<double>;
        }) {
            return self.get()->quote_cents_per_gram(grams); // native implementation
        } else {
            return self->quote_dollars_per_kilogram(grams / 1000) * 100; // fallback
        }
    })]]
    double quote_cents_per_gram(double grams) const;
};
```

If the dispatcher can't be called for a given `Impl`, for example because a `requires` clause fails, the method has no implementation and `has_vtable_for` is `false`. That makes the dispatcher a constraint as well as an adapter:

```cpp
template<typename Sig> struct IFunction;

template<typename Ret, typename... Args>
struct [[=fct::spec]] IFunction<Ret(Args...)> {
    [[=fct::dispatch_via([](auto self, Args... args) -> Ret
        requires requires {
            { (*self.get())(args...) } -> std::convertible_to<Ret>;
        }
    {
            return (*self.get())(args...);
    })]]
    Ret invoke(Args... args) const;
};

auto lambda = [](int x) {
    return x + 5;
};
auto f = fct::as_facets<IFunction<int(int)>>(&lambda);
assert(f->invoke(10) == 15);
static_assert(!fct::has_vtable_for<decltype(lambda), IFunction<void()>>);
```

### 6.6 Interface templates

Specs can be class templates or partial specializations. Each instantiation is a separate interface:

```cpp
template<class T>
struct [[=fct::spec]] IView {
    T get() const;
};

template<class T>
struct [[=fct::spec]] ICell : IView<T> {
    void set(T value);
};

template<class T> struct Cell {
    T value;

    T get() const {
        return value;
    }

    void set(T next) {
        value = next;
    }
};

Cell<std::string> text{"initial"};
fct::facets<ICell<std::string>> cell = fct::as_facets<ICell<std::string>>(&text);
fct::facets<IView<std::string>> view = cell;
cell->set("updated");
assert(view->get() == "updated");

static_assert(fct::has_vtable_for<Cell<int>, ICell<int>>);
static_assert(!fct::has_vtable_for<Cell<int>, ICell<std::string>>);
```

For how ids work with templates, see [Section 6.8](#68-interface-identity-and-runtime-queries) and [Section 6.11](#611-manually-defined-interfaces).

### 6.7 Interface inheritance and upcasts

Base classes of a spec are interface bases. Inheritance is declared on the
interface and does not depend on the implementation type, but an implementation
must satisfy the whole hierarchy:

```cpp
struct [[=fct::spec]] ITop {
    int top() const;
};

struct [[=fct::spec]] ILeft : ITop {
    int left() const;
};

struct [[=fct::spec]] IRight : ITop {
    int right() const;
};

struct [[=fct::spec]] IBottom : ILeft, IRight {
    int bottom() const;
};

Model model; // has top(), left(), right(), bottom()
fct::facets<IBottom> bottom = fct::as_facets<IBottom>(&model);

bottom->top(); // inherited methods are available directly

fct::facets<ILeft> left = bottom; // implicit upcast
fct::facets<IRight> right = bottom; // implicit upcast
fct::facets<ITop> top = bottom; // implicit upcast through a diamond
```

Upcasts are resolved at compile time and cost one pointer load per inheritance
step. They never perform a runtime query.

Conversion rules for `typed_facets<I, A...>` -> `typed_facets<J, B...>`:

- `J` must be `I` or `void`. The implementation type can be erased but not changed.
- The conversion is **implicit** when every `B` can be reached by upcast from some `A`.
- It is **explicit** when any `B` needs a runtime query (see [Section 6.8](#68-interface-identity-and-runtime-queries)).

A spec can also inherit from a [manually defined interface](#611-manually-defined-interfaces),
because both follow the same protocol.

### 6.8 Interface identity and runtime queries

An interface with an id can be found at runtime, even when it can't be reached at compile time from the handle's interfaces. Converting to a handle of that interface performs a query. The result is non-null if the object exposes the interface and null otherwise.

```cpp
struct [[=fct::spec]] [[=fct::local_id]] IRoot {
    int root() const;
};

struct [[=fct::spec]] [[=fct::local_id]] IExtra {
    int extra() const;
};

struct [[=fct::spec]] [[=fct::local_id]] IAbsent {
    int absent() const;
};

Model model; // has root() and extra()
fct::facets<IRoot> root = fct::as_facets<IRoot, IExtra>(&model);

static_assert(!std::is_convertible_v<fct::facets<IRoot>, fct::facets<IExtra>>); // implicit conversion is not allowed

fct::facets<IExtra> extra{root}; // explicit: runtime query
assert(extra && extra->extra() == 20);

fct::facets<IAbsent> absent{root}; // query fails, so the handle is null
assert(!absent);
```

`fct::opaque` carries no interfaces at all. It's useful when you want to pass an object around before choosing an interface:

```cpp
fct::opaque data = fct::as_facets<IExtra>(&model);
fct::facets<IExtra> extra{data};
```

#### 6.8.1 Choosing an id

| Source | Comparison | Use for |
| --- | --- | --- |
| `[[=fct::id("vendor.product.IFoo")]]` | Pointer equality, otherwise string equality | Interfaces shared between translation units or shared libraries |
| `[[=fct::local_id]]` | Pointer identity only (the id string is empty) | Interfaces queried within a single translation unit |
| A manual `fct::interface_id<I>` specialization | As for `id` | Manual interfaces and custom naming schemes ([Section 6.11](#611-manually-defined-interfaces)) |

Interfaces without an id still work through direct use and upcasts, but they can't be the target of a runtime query.

With templates, `local_id` gives each specialization its own id. For example, `ITemplate<double>` can't be found on an object that was registered as `ITemplate<int>`.

#### 6.8.2 Query semantics

- **The searchable set is fixed when the handle is created.** It contains the interfaces passed to `as_facets<...>` and all of their bases. An interface that the implementation happens to satisfy but that wasn't listed can't be found.
- **Query-based conversions are always explicit** (`T x{h};` or `static_cast`). Check the result with `operator bool`.
- **Queries use the object's own type information**, so any handle to the object can be queried, whatever interfaces it currently carries.
- **A query is a short linear search with id comparisons.** Keep it off hot paths: convert once and keep the resulting handle.

### 6.9 Crossing binary boundaries

A handle is a trivially copyable structure of pointers, and the vtable layout depends only on the interface declaration. That means handles can be passed between separately built modules through an `extern "C"` function. Interfaces that cross the boundary must use explicit ids so that both sides find the same interface at runtime.

```cpp
// interfaces.hpp, shared by both sides
struct [[=fct::spec]] [[=fct::id("facet.tests.abi.root")]] IRoot {
    int root_value() const;
};

struct [[=fct::spec]] [[=fct::id("facet.tests.abi.extra")]] IExtra {
    int extra_value() const;
};
```

```cpp
// plugin.cpp (shared library)
extern "C" FACET_TEST_EXPORT void facet_test_make_root(fct::facets<IRoot>* out) {
    auto handle = fct::as_facets<IRoot, IExtra>(&service); // registers both for queries
    *out = fct::facets<IRoot>(handle);
}
```

```cpp
// main.cpp (host)
fct::facets<IRoot> root;
facet_test_make_root(&root);
fct::facets<IExtra> extra{root}; // resolved by the plugin's type information, using the id
```

In this example, `FACET_TEST_EXPORT` expands to `__declspec(dllexport)` on Windows and `__attribute__((visibility("default")))` elsewhere. The host side uses the matching import macro.

Guidelines:

- **Use explicit ids.** `local_id` is valid only in the translation unit that declares it.
- **Check the types in method signatures.** Every parameter and return type must have a compatible ABI on both sides. Be especially careful with standard-library types across different toolchains or library builds.
- **Ownership crosses safely.** An owning wrapper from [Section 6.13](#613-ownership-unique-shared-and-borrowed-handles) always destroys its object through a function pointer stored in its control block. Destruction therefore runs code from the module that created the object.
- **`fct::type_info` carries its own version** (`FACET_TYPE_INFO_VERSION`, currently `0`), so the type-information record can evolve later.
- **Plan for change.** If the interfaces may change on one side but not the other, follow Section 6.10.

### 6.10 Interface evolution and versioning

Generated vtables start with a `version` field taken from `[[=fct::version(n)]]`. A method marked `[[=fct::since(n, fallback)]]` is called through the vtable only if `vtable->version >= n`. Otherwise the caller runs `fallback(self, args...)` instead and never reads the missing slot. Here `self` is the type-erased `facets<Face>`. Macro interfaces use `Face::version` and `fct::method<Name, Signature>::since<Version, Fallback>` for the same mechanism.

```cpp
struct [[=fct::spec]]
       [[=fct::id("facet.tests.versioned-api")]]
       [[=fct::version(FACET_TEST_API_LEVEL)]] IRevisioned {
    int value() const;

#if FACET_TEST_API_LEVEL >= 2
    [[=fct::since(2, [](auto self, int delta) {
        return self->value() + delta;
    })]]
    int value_after_upgrade(int delta) const;
#endif
};
```

Suppose a plugin is compiled with `FACET_TEST_API_LEVEL` set to `1`:

- Its vtables have `version == 1` and no `value_after_upgrade` slot.
- A host compiled with level `2` can still call `value_after_upgrade`, because Facet runs the fallback.
- Both sides compile the same header with different API levels.

Rules for compatible evolution:

1. **Append only.** Add new methods only at the end of the spec.
2. **Annotate new methods.** Mark each one with `since(n, fallback)` and raise `version(n)` to match.
3. **Don't change existing methods.** Don't remove, reorder or change the signature of any of them.
4. **Don't change the bases.** Don't add, remove or reorder them. Base pointers come before all methods in the vtable, so any change shifts every method slot.
5. **Remember that `since` only protects callers.** An implementation compiled against revision `n` must still implement every method of revision `n`. Combine `since` with `dispatch_via` if you want a default on the implementation side too.

### 6.11 Manually defined interfaces

When a custom vtable layout or a custom dispatch path is required, specialize the core protocol directly in namespace `fct`:

| Specialization | Provides |
| --- | --- |
| `vtable<I>` | `type`: the function-table type. You choose its layout. |
| `direct_bases<I>` | `type`: a `fct::type_list` of `direct_base<Base, Converter>` entries. Each converter maps `vtable_t<I> const*` to `vtable_t<Base> const*`. |
| `direct_methods<I>` | `type`: a `fct::type_list` of `direct_method<Name, Invoker>` entries. The invoker takes `facets<I>` followed by the method arguments. `Name` provides `template<class Slot> bind`, which defines the facade member. |
| `vtable_for<Impl, I>` | `static constexpr vtable_t<I> const* value`: the table used when `Impl` is adapted as `I`. |
| `interface_id<I>` *(optional)* | `static constexpr interface_id_t value`: enables runtime queries for `I`. |

Manual interfaces can be incomplete tag types. The [`manual`](./examples/manual/) example uses hand-written tables, names, invokers and template interface IDs. It also demonstrates inheritance in both directions between manual interfaces and the selected backend.

```cpp
struct IManualRoot;

struct root_value_name {
    template<class Slot>
    struct bind {
        int root_value() const {
            return Slot(this)();
        }
    };
};

namespace fct {
template<> struct vtable<IManualRoot> {
    struct type {
        int (*root_value)(void*);
    };
};

template<> struct direct_bases<IManualRoot> {
    using type = type_list<>;
};

template<> struct direct_methods<IManualRoot> {
    using type = type_list<direct_method<root_value_name, [](facets<IManualRoot> h) {
        return h.template vtable_at<0>()->root_value(h.get());
    }>>;
};

template<class Impl> struct vtable_for<Impl, IManualRoot> {
    static int root_value(void* p) {
        return static_cast<Impl*>(p)->value;
    }

    static constexpr vtable_t<IManualRoot> table = {
        .root_value = root_value,
    };
    static constexpr vtable_t<IManualRoot> const* value = &table;
};
}
```

A derived manual interface declares its bases with a converter:

```cpp
template<> struct direct_bases<IManualChild> {
    using type = type_list<direct_base<IManualRoot, [](vtable_t<IManualChild> const* t) {
        return &t->root;
    }>>;
};
```

For a manual interface template, you can derive an id for each specialization from the reflected type name:

```cpp
namespace fct {
template<typename T>
struct interface_id<IManualValue<T>> {
    static constexpr interface_id_t value =
        static_string::make(std::meta::display_string_of(^^IManualValue<T>)).data;
};
}
```

The spelling produced by `display_string_of` depends on the compiler. Use explicit, stable ids for interfaces that cross a shared-library, compiler or independently versioned build boundary.

Guidelines:

- **Keep tables alive.** Tables, converters and invokers must stay valid for as long as any handle refers to them. Use static-storage `constexpr` tables.
- **Keep names and signatures consistent.** A manual name type defines the facade member, and its invokers should accept the matching `facets<I>` and arguments.
- **Use Facet's tuple helpers.** Vtable storage uses `fct::tuple`, and custom invokers can access the selected table with `handle.vtable_at<I>()` or `fct::apply`.
- **Mix freely.** Core, macro and reflected interfaces follow the same protocol. For example, `struct [[=fct::spec]] IDerived : IManualBase { ... };` is valid.

---

### 6.12 Macro-defined interfaces

`<facet/macros.hpp>` provides a separate declaration path for interfaces described with reusable method-name types. Declare each operation name once with `FACET_METHOD_NAME`. Use `fct::method<Name, Signature>` to give that operation a signature in an interface.

Include `<facet/macros.hpp>` directly when only the macro declarations are needed:

```cpp
#include <facet/macros.hpp>
```

The aggregate header can enable the same declarations before it is included:

```cpp
#define FACET_ENABLE_MACROS 1
#include <facet.hpp>
```

`FACET_ENABLE_MACROS` selects declarations included by `<facet.hpp>`. Dispatch rules come from the interface declaration and its method entries.

```cpp
#include <cassert>
#include <facet/macros.hpp>

FACET_METHOD_NAME(RootValue, root_value);
FACET_METHOD_NAME(Read, read);

struct IRoot : fct::interface<IRoot, fct::method<RootValue, int()>> {};
struct IReader : fct::interface<IReader, fct::extends<IRoot>, fct::method<Read, int()>> {};

struct Reader {
    int root_value() const { return 10; }
    int read() const { return 20; }
};

Reader reader;
auto handle = fct::as_facets<IReader>(&reader);
assert(handle->root_value() == 10);
assert(handle->read() == 20);
```

`fct::interface<Self, Entries...>` takes the interface being declared as its first argument. Only the remaining arguments contribute vtable entries, one per base interface or method in declaration order. The first argument must be the exact interface type that derives from `fct::interface`. Append new methods when an interface must evolve across a binary boundary. Keep existing entries and base interfaces in the same order across an ABI boundary.

Declare each direct base with its own `fct::extends<Base>` entry. The base can be a macro, reflected or manually defined interface. A reflected interface can derive from a macro interface using ordinary C++ inheritance. Both forms support implicit handle upcasts.

The first argument to `FACET_METHOD_NAME` names the reusable operation type. The second argument names the member function used by the default dispatcher. Pair the name type with a function signature written as `Return(Arguments...)` in `fct::method`.

```cpp
FACET_METHOD_NAME(Quote, quote);

struct IQuote : fct::interface<IQuote, fct::method<Quote, double(double)>> {};
```

Reuse one name type for overloads of the same operation. Each signature becomes a separate vtable entry and facade overload:

```cpp
FACET_METHOD_NAME(Calculate, calculate);

struct ICalculator : fct::interface<ICalculator,
    fct::method<Calculate, int(int)>,
    fct::method<Calculate, double(double)>> {};
```

The macro dispatcher checks the static form first. It calls `Impl::member_name(self, args...)` with a `typed_facets<Impl, Face>` handle when that expression is well formed and convertible to the declared return type. It uses `self.get()->member_name(args...)` when the static form is unavailable. Overload resolution inside the selected expression follows ordinary C++ rules. A static function is selected whenever both forms are viable. The macro path compares the two forms by viability and applies overload resolution inside the selected form.

If neither form is usable, `vtable_for<Impl, Face>` is unavailable and binding `Impl` to that interface fails at compile time.

```cpp
FACET_METHOD_NAME(Select, select);

struct ISelect : fct::interface<ISelect, fct::method<Select, int(int)>> {};

struct Selector {
    int select(int value) const { return value + 1; }

    static int select(fct::typed_facets<Selector, ISelect>, int value) {
        return value + 2;
    }
};
```

`Selector` uses the static overload for `ISelect` because it is viable.

Define a fallback as a named `inline constexpr` callable and reference it directly in the interface with `::since<Version, Fallback>`.

```cpp
FACET_METHOD_NAME(Value, value);
FACET_METHOD_NAME(ValueAfterUpgrade, value_after_upgrade);

inline constexpr auto upgrade_value = [](auto self, int delta) {
    return self->value() + delta;
};

struct IRevisioned : fct::interface<IRevisioned,
    fct::method<Value, int()>,
    fct::method<ValueAfterUpgrade, int(int)>::since<2, upgrade_value>> {
    static constexpr fct::interface_version_t version = 2;
};
```

`interface<Self, Entries...>` stores version zero unless `Self::version` supplies another value. When a caller uses a table with a lower version than the method's `since` value, the caller invokes the fallback with `facets<Self>` and the method arguments. The fallback is a call-side compatibility path. The implementation still needs to provide every method in the revision it implements.

For a custom dispatcher, define a named `inline constexpr` callable and reference it on the method with `::dispatch_via<Dispatcher>`. The dispatcher receives `typed_facets<Impl, Face>` followed by the method arguments.

```cpp
FACET_METHOD_NAME(NormalizedQuote, normalized_quote);

inline constexpr auto normalized_quote_adapter = [](auto self, double kg) {
    return self.get()->quote_grams(kg * 1000.0);
};

struct INormalizedQuote : fct::interface<INormalizedQuote,
    fct::method<NormalizedQuote, double(double)>::dispatch_via<normalized_quote_adapter>> {};
```

`dispatch_via` replaces the default static and member lookup for that method.

A macro interface can declare its runtime ID alongside its methods. Use a stable string for queries across shared libraries.

```cpp
struct IRoot : fct::interface<IRoot, fct::method<RootValue, int()>> {
    static constexpr char id[] = "vendor.product.IRoot";
};
```

For a local ID, declare `static constexpr char id[] = "";` inside the interface. The array's address distinguishes interfaces, including individual template specializations. Runtime query IDs come from `id` or an explicit `fct::interface_id<Face>` specialization. Direct use and upcasts remain available when an interface has no query ID.

The same `FACET_METHOD_NAME` declaration must be reused when the same operation participates in overload resolution across interfaces. Method names are represented by types in the facade, so one overload set requires the same name type even when member names match.

---

### 6.13 Ownership: unique, shared and borrowed handles

`<facet/memory.hpp>` adds owning wrappers around handles. Each wrapper stores a handle and a pointer to a heap-allocated control block that contains the object.

| Wrapper | Aliases | Semantics |
| --- | --- | --- |
| `unique_typed_facets<Impl, Faces...>` | `unique_facets<Faces...>`, `unique_opaque` | Sole owner. Move-only. |
| `shared_typed_facets<Impl, Faces...>` | `shared_facets<Faces...>`, `shared_opaque` | Shared owner with an atomic reference count. Copyable. |
| `borrowed_typed_facets<Impl, Faces...>` | `borrowed_facets<Faces...>`, `borrowed_opaque` | Non-owning view of a shared object that can be turned back into a shared owner. |

```cpp
#include <facet/memory.hpp>

auto shared = fct::make_shared<Tracked, ICounter>(); // shared_typed_facets<Tracked, ICounter>
auto copy = shared; // refcount + 1
fct::borrowed_facets<ICounter> view = copy; // no refcount change
fct::shared_facets<ICounter> retained = view; // back to shared: refcount + 1
fct::shared_facets<ICounter> erased = std::move(shared); // move: shared becomes null

auto unique = fct::make_unique<Tracked, ICounter>();
fct::unique_facets<ICounter> owned = std::move(unique); // ownership transferred
```

Always write `fct::make_shared` and `fct::make_unique` with the namespace, so they are not confused with `std::make_shared` and `std::make_unique`.

Conversions between wrappers follow the same implicit/explicit rules as plain handles:

| From -> To | `unique` | `shared` | `borrowed` |
| --- | --- | --- | --- |
| `unique` | move only | - | - |
| `shared` | - | copy (adds a reference) or move | borrow |
| `borrowed` | - | copy (adds a reference) | borrow |

All wrappers forward `operator->`, `operator*`, `as<Face>()` and `get()`. `handle()` returns the underlying non-owning `typed_facets`. `operator bool` also requires a non-null control block.

> **`borrowed_facets` is not a weak pointer.** It doesn't keep the control block or the object alive, and it can't detect that the object has expired. Keep a shared owner alive while you use a borrowed view or turn it back into a shared handle. Otherwise the view dangles.

#### 6.13.1 Shared from self

An implementation that derives from `fct::enable_shared_from_self<Self>` and is created with `fct::make_shared` can get owning or borrowed handles to itself from a typed handle. This is usually done in a static interface-aware function:

```cpp
struct [[=fct::spec]] IRetainable {
    fct::shared_facets<IRetainable> retain() const;
};

struct Retainable : fct::enable_shared_from_self<Retainable> {
    static fct::shared_facets<IRetainable>
    retain(fct::typed_facets<Retainable, IRetainable> self) {
        return fct::shared_from(self); // or fct::borrowed_from(self)
    }
};

auto obj = fct::make_shared<Retainable, IRetainable>();
fct::shared_facets<IRetainable> again = obj->retain();
```

`shared_from` adds a reference. `borrowed_from` returns a `borrowed_typed_facets` without adding one. Don't use either for objects created with `as_facets` or `make_unique`: their control link is null, so the resulting wrappers test `false`.

## 7. API reference

All entities are in namespace `fct`.

### 7.1 `<facet.hpp>`

#### 7.1.1 Handles

| Entity | Description |
| --- | --- |
| `typed_facets<Impl, Faces...>` | Non-owning handle. Members: `Impl* data`, `type_info const* rtti`, `tuple<vtable_t<Faces> const*...> vtables`. |
| `facets<Faces...>` | `typed_facets<void, Faces...>` |
| `opaque` | `facets<>` |
| `as_facets<Faces...>(Impl*)` | Creates a handle with generated vtables and type information. |

#### 7.1.2 Handle members

| Member | Description |
| --- | --- |
| `operator typed_facets<Base, Tos...>()` | Implicit if every `To` can be upcast to and `Base` is `Impl` or `void`. Explicit if any needs a query or `Base` is not `void` but `Impl` is. |
| `h->m(args...)`, `(*h).m(args...)` | Calls through the combined facade of all `Faces` and their bases. |
| `h.as<Face>()` | Facade limited to the methods declared directly in `Face`. |
| `h.get()` | Returns `data`, typed as `Impl*`. |
| `h.vtable_at<I>()` | Returns the vtable pointer at index `I` in the tuple of vtables. |
| `explicit operator bool` | True when `data` and every vtable pointer are non-null. |
| `vtable_upcast<To>()`, `vtable_query<To>()`, `vtable_upcast_or_query<To>()` | Low-level vtable access. |
| `is_upcastable<To>`, `is_queryable<To>`, `is_upcastable_or_queryable<To>` | Static capability checks. |

#### 7.1.3 Interface protocol and facades

| Entity | Description |
| --- | --- |
| `vtable<Face>::type`, `vtable_t<Face>` | Function-table type. |
| `vtable_for<Impl, Face>::value`, `vtable_for_v`, `has_vtable_for` | The vtable for an implementation, and a concept that tests whether it exists. |
| `direct_method<Name, Invoker>` | Represents a direct method entry for the interface. `Name` supplies the facade binding and `Invoker` is the compile-time callable. |
| `direct_methods<Face>::type`, `direct_methods_t` | Type list of the direct method entries for `Face`. |
| `direct_base<Base, Converter>` | Represents a direct base entry for the interface. `Converter` maps the derived vtable to the base vtable. |
| `direct_bases<Face>::type`, `direct_bases_t` | Type list of the direct base entries for `Face`. |
| `interface_id<Face>::value`, `interface_id_v`, `has_interface_id` | Interface id (`interface_id_t`, which is `char const*`). |
| `interface_id_equal(a, b)` | Pointer equality, otherwise equality of non-empty strings. |
| `type_info` | Type information record for an object, containing the version and query function. |
| `type_info_for<Impl, Faces...>`, `type_info_for_v`, `has_type_info_for` | Generated type information for the closure of `Faces`. |
| `facade<Self, Face>` | Generated facade for the methods declared directly in `Face`. |
| `combined_facade<Self, Faces...>` | Generated facade for the closure of all `Faces`. |

#### 7.1.4 Cast customization points

| Entity | Description |
| --- | --- |
| `vtable_upcast_customizer<To, From>` | Upcast implementation. The default walks `direct_bases`. |
| `upcastable_from<To, From>`, `vtable_upcast_from<To, From>(vt)` | Concept and null-safe helper for upcasts. |
| `vtable_query_customizer<To>` | Query implementation. The default calls `rtti->query(data, interface_id_v<To>)`. |
| `queryable<To>`, `vtable_query_with<To>(rtti, data)` | Concept and helper for queries. The helper returns `nullptr` when `data` is null. |

#### 7.1.5 Utilities

| Entity | Description |
| --- | --- |
| `tuple<Ts...>` | Recursive aggregate tuple with a predictable layout. Used to store vtables. |
| `get<I>(t)`, `apply(f, t)` | Element access and application for `fct::tuple`. Don't use `std::get` or `std::apply`. |

### 7.2 `<facet/reflection.hpp>`

#### 7.2.1 Spec annotations

| Entity | Applies to | Description |
| --- | --- | --- |
| `spec` / `spec_t` | Interface | Marks a class as a reflected interface spec. |
| `id("id")` / `id_t` | Interface | Stable interface id, compared by pointer or by string. |
| `local_id` / `local_id_t` | Interface | Interface id that is valid within one translation unit. |
| `version(n)` / `version_t` | Interface | Interface revision (`interface_version_t`, which is `std::uint64_t`). Default 0. |
| `since(n, fallback)` / `since_t` | Method | Method added in revision `n`. Callers run `fallback(facets<Face>, args...)` when the vtable is older. |
| `dispatch_via(f)` / `dispatch_via_t` | Method | Custom dispatcher, called as `f(typed_facets<Impl, Face>, args...)`. |

#### 7.2.2 Generated protocol

For every `[[=fct::spec]]` type `Face`, this header provides `vtable<Face>`, `direct_methods<Face>` and `direct_bases<Face>`. It also provides `vtable_for<Impl, Face>` (constrained so that it exists only when every base and method can be satisfied). See [Generated vtables](#83-generated-vtables).

`static_string` stores a null-terminated string in static storage. Build one with `static_string::make(sv)` (`consteval`) and read it with `view()`.

### 7.3 `<facet/macros.hpp>`

| Entity | Description |
| --- | --- |
| `FACET_METHOD_NAME(type_name, member_name)` | Declares the name type `type_name` for the facade member `member_name` and supplies its default dispatcher. |
| `method<Name, Signature>` | Declares a method entry with the given name type and function signature. |
| `interface<Self, Entries...>` | Generates the vtable layout and protocol specializations for `Self` from its base-interface and method entries. `Self::version` defaults to zero and entry order defines the layout. |
| `extends<Base>` | Declares one direct base interface in the entry list. |
| `fct::method<Name, Signature>::dispatch_via<Dispatcher>` | Creates a method entry with a custom implementation dispatcher. `Dispatcher` receives `typed_facets<Impl, Face>` and the method arguments. |
| `fct::method<Name, Signature>::since<Version, Fallback>` | Creates a method entry with a call-side version fallback. The fallback receives `facets<Face>` and the method arguments. |

The same `FACET_METHOD_NAME` declaration must be reused when the same operation participates in overload resolution across interfaces. Method names are represented by types in the facade.

### 7.4 `<facet/memory.hpp>`

#### 7.4.1 Wrappers

| Entity | Description |
| --- | --- |
| `unique_typed_facets<Impl, Faces...>`, `unique_facets<Faces...>`, `unique_opaque` | Unique ownership. Move-only. |
| `shared_typed_facets<Impl, Faces...>`, `shared_facets<Faces...>`, `shared_opaque` | Shared ownership with an atomic reference count. |
| `borrowed_typed_facets<Impl, Faces...>`, `borrowed_facets<Faces...>`, `borrowed_opaque` | Borrowed view of a shared object. |

Every wrapper provides `operator->`, `operator*`, `as<Face>()`, `get()`, `vtable_at<I>()`, `explicit operator bool` and `handle()`. `unique` and `shared` also provide `swap()`. For the conversions between wrappers, see [Section 6.13](#613-ownership-unique-shared-and-borrowed-handles).

#### 7.4.2 Factories and shared from self

| Entity | Description |
| --- | --- |
| `make_unique<Impl, Faces...>(args...)` | Allocates a unique control block that contains `Impl(args...)`. |
| `make_shared<Impl, Faces...>(args...)` | Allocates a shared control block that contains `Impl(args...)`. |
| `enable_shared_from_self<Self>` | Base class that receives the control-block link from `make_shared`. |
| `shared_from(typed_facets<Impl, Faces...>)` | Returns a `shared_typed_facets` and adds a reference. |
| `borrowed_from(typed_facets<Impl, Faces...>)` | Returns a `borrowed_typed_facets`. |

---

## 8. Design and implementation

### 8.1 Handle layout

```text
typed_facets<Impl, F1, ..., Fn>
+-----------------------+
| Impl* data            | ----> object pointer
| type_info const* rtti | ----> version + query(void*, id)
| vtable_t<F1> const*   | --+
| ...                   | --+-> fct::tuple (recursive aggregate)
| vtable_t<Fn> const*   | --+
+-----------------------+
```

A handle is `n + 2` pointers wide, standard-layout and trivially copyable. `fct::tuple` is a recursive aggregate with predictable layout. Unlike `std::tuple`, its layout is stable, which is why it is used for storage that crosses binary boundaries.

### 8.2 Interface protocol

The core header knows nothing about specs. It reads only these specializations:

- `vtable<Face>::type`
- `direct_methods<Face>::type` (name and invoker)
- `direct_bases<Face>::type` (base type and vtable converter)
- `vtable_for<Impl, Face>::value`
- optionally, `interface_id<Face>::value`

`<facet/reflection.hpp>`, `<facet/macros.hpp>` and hand-written specializations are sources of these protocol types. The *interface closure* of a face is the face plus all of its direct and indirect bases, collected depth-first without duplicates. It's computed only through `direct_bases`, so core, macro and reflected interfaces combine through the same path.

### 8.3 Generated vtables

For the following spec:

```cpp
struct [[=fct::spec]] [[=fct::version(2)]] IDerived : IBase {
    int get() const;
    void set(int);
};
```

`from_spec_def<Face>` reflects over the class and defines an aggregate equivalent to this:

```cpp
struct vtable_type {
    interface_version_t version; // interface_version (2)
    vtable_t<IBase> const* _; // one pointer per direct base, in declaration order
    int (*_)(fct::facets<IDerived>); // one function pointer per method, in declaration order
    void (*_)(fct::facets<IDerived>, int);
};
```

The fields use the placeholder name `_` and are accessed only through reflection.

Each `(Impl, Face)` pair gets one `static constexpr` table instance. Its method slots point to thunks. Each thunk rebuilds a `typed_facets<Impl, Face>` from the erased handle and calls the selected dispatcher: either an implementation function or a `dispatch_via` callable. `has_vtable_for` is true only if every base has a vtable for `Impl` and every method resolves to a dispatcher.

On the calling side, each method has an *invoker* that loads the handle's first vtable. If the method carries `since(n, fallback)` and the table's `version` is less than `n`, the invoker calls the fallback. Otherwise it calls the slot.

For `fct::interface<Self, Entries...>`, the generated table contains the version followed by one tuple entry for each base or method entry. A base entry stores its base vtable pointer. A method entry stores a function pointer with the signature `R (*)(facets<Self>, Args...)`.

### 8.4 Implementation lookup

For each `Impl`, Facet collects the public static and public non-static member functions of `Impl` and its public bases once (`static_candidates_v` and `member_candidates_v`). For each method, it then:

1. Keeps only the candidates with the method's name.
2. Tests each one with `std::meta::can_substitute` against constrained dispatcher variable templates. This detects unusable candidates without causing hard errors.
3. Checks whether the candidate is exact by comparing parameter types through reflection.

The precedence is described in [Section 6.4](#64-implementation-lookup-rules).

### 8.5 Facades

`combined_facade<Self, Faces...>` is a statically composed class. It inherits one `Name::bind<Slot>` base for each distinct method-name type in the interface closure. Each slot collects the invokers that share that name type. Its `operator()`:

1. Recovers the handle through the bound name object.
2. Calls an overload set built from the matching invokers, passing the handle and the forwarded arguments.

Each invoker takes `facets<Face>` as its first parameter, and the handle converts to that type by implicit upcast. Normal C++ overload resolution then picks the right interface method. `FACET_METHOD_NAME` supplies a name type with the required binding, and reflection creates equivalent name types from method identifiers. `typed_facets::operator->` reinterprets the handle's address as a pointer to this facade. `as<Face>()` does the same with a single-interface facade.

### 8.6 Upcasts

The default `vtable_upcast_customizer<To, From>` returns the table unchanged when `To == From`. Otherwise it picks the **first** direct base, in declaration order, from which `To` can be reached. It applies that base's converter and recurses. All of this is decided at compile time. In a diamond the leftmost path is used. For reflected specs, every path leads to equivalent tables for the same `Impl`.

### 8.7 Queries and type information

`type_info_for<Impl, Faces...>` generates a static `type_info`. Its `query(void*, id)` function walks the closure of every face listed in `as_facets`. It compares ids with `interface_id_equal` and returns the upcast vtable, or `nullptr` if nothing matches. The query function belongs to the module that created the handle. That's why a host can query objects from a plugin without knowing their implementation types.

`local_id` gives an interface an empty string as its id. Empty strings never match by content, so only the address can match. Explicit ids can also match by content, which makes them reliable across module boundaries.

### 8.8 Ownership control blocks

`make_unique` and `make_shared` allocate one block that holds a small header followed by the `Impl` object:

- **Unique header:** a `destroy` function pointer.
- **Shared header:** a 32-bit reference count and `destroy`. The count is updated with `std::atomic_ref`, using a relaxed increment and an acquire-release decrement.

Because `destroy` is stored in the block, destruction always runs code from the module that created the object. For `enable_shared_from_self` types, the control block also writes its own address into the object during construction.

---

## 9. Examples and verification

The [`examples/`](./examples/) directory contains programs that check themselves with `assert`. Don't build them with `NDEBUG`.

Each runner lists individual test builds with a name, an example directory and compiler flags. Dual-backend examples use macro declarations by default. For a reflection build with GCC, `-std=c++26 -freflection` enables compiler support and `-DFACET_EXAMPLE_REFLECTION` selects the example's reflection declarations. Each variant of `abi` and `evolution` builds its host and plugin with the same flags.

| Example | Demonstrates |
| --- | --- |
| [`basic`](./examples/basic/) | `as_facets`, inheritance, interface templates, `has_vtable_for` |
| [`upcast`](./examples/upcast/) | Implicit conversions from the bottom of a diamond to each branch and the common base |
| [`query`](./examples/query/) | Successful and failed queries from interface and opaque handles, distinct IDs for template specializations |
| [`overload`](./examples/overload/) | Overloads within one interface and across interfaces, inherited overloads with custom dispatch, interface-specific static dispatch, `as<Face>()` |
| [`dispatch`](./examples/dispatch/) | Static and non-static lookup precedence, custom and constrained dispatchers |
| [`manual`](./examples/manual/) | Hand-written interfaces and template IDs, embedded base tables, and upcasts between manual and macro or reflected interfaces in both inheritance directions |
| [`memory`](./examples/memory/) | `make_unique`, `make_shared`, borrowed views, `enable_shared_from_self` |
| [`abi`](./examples/abi/) | Passing handles across a shared-library boundary and querying with `id` |
| [`evolution`](./examples/evolution/) | `version` and `since`: a level-2 host using a level-1 plugin |

To build and run every example, run one of these from the repository root:

```bash
./scripts/run-tests
```

```powershell
.\scripts\run-tests.ps1
```

What the scripts do:

- **Build location:** everything is built in a temporary directory that's removed afterwards.
- **Standalone examples:** compiled and run directly.
- **Shared-library examples:** the plugin is built as a shared library first. That's a `.so` with an rpath on Unix-like systems, or a DLL with an import library on Windows.
- **Result:** `All tests passed.` is printed when every program succeeds.

The runners use `g++-16` by default on Unix-like platforms and `g++` on Windows (a MinGW-style GCC, since `--out-implib` is used). Set `CXX` to use a different compiler:

```bash
CXX=/path/to/compiler ./scripts/run-tests
```

```powershell
$env:CXX = "C:\path\to\compiler.exe"
.\scripts\run-tests.ps1
```

---

## 10. License

Facet is released under the [MIT License](./LICENSE). Copyright (c) 2026 Jemtaly.
