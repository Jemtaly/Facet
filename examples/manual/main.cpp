#include <cassert>
#include <typeinfo>

#include "interfaces.hpp"

struct Counter {
    int value;
};

void test_manual_interface() {
    Counter counter{42};
    auto handle = fct::as_facets<IManualCounter>(&counter);
    assert(handle->count() == 42);

    fct::facets<IManualReader> reader{handle};
    assert(reader->read() == 42);

    fct::facets<IManualRoot> root{reader};
    assert(root->root_value() == 42);

    fct::facets<IManualCounter> recast{reader};
    assert(recast);
    assert(recast->count() == 42);
}

struct Derived {
    int root() const {
        return 7;
    }

    int base() {
        return 12;
    }

    int derived() {
        return 34;
    }
};

void test_manual_derived_from_backend() {
    Derived model;
    fct::facets<IManualBase> base = fct::as_facets<IManualBase>(&model);
    assert(base->base() == 12);
    assert(base->root() == 7);

    fct::facets<IRoot> root = base;
    assert(root->root() == 7);
}

void test_backend_derived_from_manual() {
    Derived derived;
    auto handle = fct::as_facets<IDerived>(&derived);
    assert(handle->base() == 12);
    assert(handle->derived() == 34);

    fct::facets<IManualBase> base = handle;
    assert(base->base() == 12);
    fct::facets<IRoot> root = handle;
    assert(root->root() == 7);
}

struct ValueModel {
    int value;
};

void test_manual_template_interface() {
    ValueModel model{56};
    auto handle = fct::as_facets<IManualValue<int>>(&model);
    fct::opaque data = handle;

    fct::facets<IManualValue<int>> value{data};
    assert(value);
    assert(value->value() == 56);
    assert(value->type() == typeid(ValueModel));
    value->bind(78);
    assert(model.value == 78);

    fct::facets<IManualValue<double>> wrong_value{data};
    assert(!wrong_value);
}

int main() {
    test_manual_interface();
    test_manual_derived_from_backend();
    test_backend_derived_from_manual();
    test_manual_template_interface();
}
