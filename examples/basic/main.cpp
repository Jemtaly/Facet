#include <cassert>
#include <string>

#include "interfaces.hpp"

struct NamedModel {
    std::string name_;

    std::string name() const {
        return name_;
    }
};

struct AnonymousModel {};

void test_basic_interface() {
    NamedModel model{"example"};
    auto handle = fct::as_facets<INamed>(&model);
    fct::facets<INamed> named = handle;
    assert(named);
    assert(named->name() == "example");
    handle.get()->name_ = "updated";
    assert(named->name() == "updated");

    static_assert(fct::has_vtable_for<NamedModel, INamed>);
    static_assert(!fct::has_vtable_for<AnonymousModel, INamed>);
}

struct GoodBaseModel {
    int base() const { return 1; }
};

struct BadBaseModel {};

struct GoodDerivedModel {
    int base() const { return 1; }
    int derived() const { return 2; }
};

struct BadDerivedModel {
    int derived() const { return 2; }
};

void test_basic_interface_inheritance() {
    GoodBaseModel good_base;
    auto good_base_handle = fct::as_facets<IBase>(&good_base);
    assert(good_base_handle);
    assert(good_base_handle->base() == 1);

    static_assert(fct::has_vtable_for<GoodBaseModel, IBase>);
    static_assert(!fct::has_vtable_for<BadBaseModel, IBase>);

    GoodDerivedModel good_derived;
    auto good_derived_handle = fct::as_facets<IDerived>(&good_derived);
    assert(good_derived_handle);
    assert(good_derived_handle->base() == 1);
    assert(good_derived_handle->derived() == 2);

    static_assert(fct::has_vtable_for<GoodDerivedModel, IDerived>);
    static_assert(!fct::has_vtable_for<BadDerivedModel, IDerived>);
}

template<class T>
struct Cell {
    T value;

    T get() const {
        return value;
    }

    void set(T next) {
        value = next;
    }
};

void test_template_interface() {
    Cell<std::string> text{"initial"};
    fct::facets<ICell<std::string>> cell = fct::as_facets<ICell<std::string>>(&text);
    fct::facets<IView<std::string>> view = cell;
    assert(view->get() == "initial");
    cell->set("updated");
    assert(view->get() == "updated");

    static_assert(fct::has_vtable_for<Cell<int>, ICell<int>>);
    static_assert(fct::has_vtable_for<Cell<std::string>, ICell<std::string>>);
    static_assert(!fct::has_vtable_for<Cell<int>, ICell<std::string>>);
    static_assert(!fct::has_vtable_for<Cell<std::string>, ICell<int>>);
}

int main() {
    test_basic_interface();
    test_basic_interface_inheritance();
    test_template_interface();
}
