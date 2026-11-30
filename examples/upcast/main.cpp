#include <cassert>

#include "interfaces.hpp"

struct Model {
    int top() const {
        return 1;
    }

    int left() const {
        return 2;
    }

    int right() const {
        return 3;
    }

    int bottom() const {
        return 4;
    }
};

void test_diamond_upcast() {
    Model model;
    fct::facets<IBottom> bottom = fct::as_facets<IBottom>(&model);
    assert(bottom);
    assert(bottom->top() == 1);
    assert(bottom->left() == 2);
    assert(bottom->right() == 3);
    assert(bottom->bottom() == 4);

    fct::facets<ILeft> left = bottom;
    assert(left);
    assert(left->top() == 1);
    assert(left->left() == 2);

    fct::facets<IRight> right = bottom;
    assert(right);
    assert(right->top() == 1);
    assert(right->right() == 3);

    fct::facets<ITop> top = bottom;
    assert(top);
    assert(top->top() == 1);
}

int main() {
    test_diamond_upcast();
}
