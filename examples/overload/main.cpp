#include <cassert>
#include <string>

#include "interfaces.hpp"

struct Calculator {
    int calculate(int value) const {
        return value * 3;
    }

    double calculate(double value) const {
        return value * 2.5;
    }
};

void test_overload_within_single_interface() {
    Calculator calculator;
    auto handle = fct::as_facets<ICalculator>(&calculator);
    assert(handle->calculate(2) == 6);
    assert(handle->calculate(2.0) == 5.0);
}

struct Channel {
    std::string send(int index) const {
        return std::to_string(index);
    }

    double send(double index) const {
        return index * 0.5;
    }
};

void test_overload_between_different_interfaces() {
    Channel channel;
    auto handle = fct::as_facets<ITextChannel, IIndexChannel>(&channel);
    assert(handle->send(2) == "2");
    assert(handle->send(2.0) == 1.0);
}

struct ConflictModel {
    static int value(fct::typed_facets<ConflictModel, ILeft>) {
        return 1;
    }

    static int value(fct::typed_facets<ConflictModel, IRight>) {
        return 2;
    }
};

void test_conflict_between_different_interfaces() {
    ConflictModel model;
    auto handle = fct::as_facets<ILeft, IRight>(&model);
    assert(handle.as<ILeft>()->value() == 1);
    assert(handle.as<IRight>()->value() == 2);
}

struct Counter {
    int value = 0;

    int increment() {
        return add(1);
    }

    int add(int step) {
        return value += step;
    }
};

void test_inherited_overload() {
    Counter counter;
    auto handle = fct::as_facets<IAdjustableCounter>(&counter);
    assert(handle->increment() == 1);
    assert(handle->increment(4) == 5);

    fct::facets<ICounter> base = handle;
    assert(base->increment() == 6);
}

int main() {
    test_overload_within_single_interface();
    test_inherited_overload();
    test_overload_between_different_interfaces();
    test_conflict_between_different_interfaces();
}
