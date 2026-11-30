#include <array>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <cassert>
#include <limits>

#define CACHE_VALUES 16

namespace CacheOptimized {

class RBTree {
private:

    static const std::uint8_t RED = 0;
    static const std::uint8_t BLACK = 1;

    struct Node {

        alignas(64) std::array<int, CACHE_VALUES> values;

        std::uint8_t size;
        int min_value;
        int max_value;

        Node* left;
        Node* right;
        Node* parent;

        std::uint8_t color;

        bool has_value(int value) const {
            for (std::uint8_t i = 0; i < size; ++i) {
                if (values[i] == value)
                    return true;
            }
            return false;
        }

        void add_value(int value) {
            assert(size < CACHE_VALUES);

            values[size++] = value;

            min_value = std::min(min_value, value);
            max_value = std::max(max_value, value);
        }

        void remove_value(int value) {

            bool found = false;

            for (std::uint8_t i = 0; i < size; ++i) {

                if (values[i] == value) {
                    std::swap(values[i], values[size - 1]);
                    --size;
                    found = true;
                    break;
                }
            }

            assert(found);
            assert(size > 0);

            min_value = std::numeric_limits<int>::max();
            max_value = std::numeric_limits<int>::min();

            for (std::uint8_t i = 0; i < size; ++i) {
                min_value = std::min(min_value, values[i]);
                max_value = std::max(max_value, values[i]);
            }
        }

        void replace_min_value(int value) {

            int old_min = min_value;

            for (std::uint8_t i = 0; i < size; ++i) {

                if (values[i] == old_min) {
                    values[i] = value;
                    break;
                }
            }

            min_value = std::numeric_limits<int>::max();
            max_value = std::numeric_limits<int>::min();

            for (std::uint8_t i = 0; i < size; ++i) {
                min_value = std::min(min_value, values[i]);
                max_value = std::max(max_value, values[i]);
            }
        }

        bool is_full() const {
            return size == CACHE_VALUES;
        }

        Node(int value, std::uint8_t color, Node* nil)
            : size(1),
              min_value(value),
              max_value(value),
              left(nil),
              right(nil),
              parent(nil),
              color(color) {

            values[0] = value;
        }
    };


    Node* root;
    Node* NIL;


    // =====================================================
    // ROTATIONS
    // =====================================================

    void left_rotate(Node* x) {

        Node* y = x->right;

        x->right = y->left;

        if (y->left != NIL)
            y->left->parent = x;

        y->parent = x->parent;

        if (x->parent == NIL)
            root = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;

        y->left = x;
        x->parent = y;
    }


    void right_rotate(Node* x) {

        Node* y = x->left;

        x->left = y->right;

        if (y->right != NIL)
            y->right->parent = x;

        y->parent = x->parent;

        if (x->parent == NIL)
            root = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;

        y->right = x;
        x->parent = y;
    }


    // =====================================================
    // INSERT FIXUP
    // =====================================================

    void insert_fixup(Node* z) {

        while (z->parent->color == RED) {

            if (z->parent == z->parent->parent->left) {

                Node* uncle = z->parent->parent->right;

                // Case 1: Uncle RED
                if (uncle->color == RED) {

                    z->parent->color = BLACK;
                    uncle->color = BLACK;

                    z->parent->parent->color = RED;

                    z = z->parent->parent;
                }
                else {

                    // Case 2: Triangle
                    if (z == z->parent->right) {
                        z = z->parent;
                        left_rotate(z);
                    }

                    // Case 3: Line
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;

                    right_rotate(z->parent->parent);
                }
            }
            else {

                Node* uncle = z->parent->parent->left;

                // Case 1: Uncle RED
                if (uncle->color == RED) {

                    z->parent->color = BLACK;
                    uncle->color = BLACK;

                    z->parent->parent->color = RED;

                    z = z->parent->parent;
                }
                else {

                    // Case 2: Triangle
                    if (z == z->parent->left) {
                        z = z->parent;
                        right_rotate(z);
                    }

                    // Case 3: Line
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;

                    left_rotate(z->parent->parent);
                }
            }
        }

        root->color = BLACK;
    }


    // =====================================================
    // INSERT
    // =====================================================

    void insert_impl(int value) {

        Node* current = root;
        Node* parent = NIL;

        while (current != NIL) {

            parent = current;

            // Go left
            if (value < current->min_value) {

                if (current->left == NIL && !current->is_full()) {
                    current->add_value(value);
                    return;
                }

                current = current->left;
            }

            // Go right
            else if (value > current->max_value) {

                if (current->right == NIL && !current->is_full()) {
                    current->add_value(value);
                    return;
                }

                current = current->right;
            }

            // Value inside current interval
            else {

                if (current->has_value(value))
                    return;

                if (!current->is_full()) {
                    current->add_value(value);
                    return;
                }

                int old_min = current->min_value;

                current->replace_min_value(value);

                value = old_min;
                current = current->left;
            }
        }

        Node* node = new Node(value, RED, NIL);
        node->parent = parent;

        if (parent == NIL)
            root = node;
        else if (value < parent->min_value)
            parent->left = node;
        else {
            assert(value > parent->max_value);
            parent->right = node;
        }

        insert_fixup(node);
    }


    // =====================================================
    // SEARCH
    // =====================================================

    Node* search_node(int value) const {

        Node* current = root;

        while (current != NIL) {

            if (value >= current->min_value &&
                value <= current->max_value) {

                if (current->has_value(value))
                    return current;

                return NIL;
            }

            if (value < current->min_value)
                current = current->left;
            else
                current = current->right;
        }

        return NIL;
    }


    // =====================================================
    // MINIMUM
    // =====================================================

    Node* minimum(Node* node) const {

        while (node->left != NIL)
            node = node->left;

        return node;
    }


    // =====================================================
    // TRANSPLANT
    // =====================================================

    void transplant(Node* u, Node* v) {

        if (u->parent == NIL)
            root = v;

        else if (u == u->parent->left)
            u->parent->left = v;

        else
            u->parent->right = v;

        v->parent = u->parent;
    }


    // =====================================================
    // DELETE FIXUP
    // =====================================================

    void delete_fixup(Node* x) {

        while (x != root && x->color == BLACK) {

            if (x == x->parent->left) {

                Node* sibling = x->parent->right;

                // Case 1: Sibling RED
                if (sibling->color == RED) {

                    sibling->color = BLACK;
                    x->parent->color = RED;

                    left_rotate(x->parent);

                    sibling = x->parent->right;
                }

                // Case 2: Both children BLACK
                if (sibling->left->color == BLACK &&
                    sibling->right->color == BLACK) {

                    if (sibling != NIL)
                        sibling->color = RED;

                    x = x->parent;
                }
                else {

                    // Case 3: Far child BLACK
                    if (sibling->right->color == BLACK) {

                        sibling->left->color = BLACK;
                        sibling->color = RED;

                        right_rotate(sibling);

                        sibling = x->parent->right;
                    }

                    // Case 4: Far child RED
                    sibling->color = x->parent->color;

                    x->parent->color = BLACK;
                    sibling->right->color = BLACK;

                    left_rotate(x->parent);

                    x = root;
                }
            }
            else {

                Node* sibling = x->parent->left;

                // Case 1: Sibling RED
                if (sibling->color == RED) {

                    sibling->color = BLACK;
                    x->parent->color = RED;

                    right_rotate(x->parent);

                    sibling = x->parent->left;
                }

                // Case 2: Both children BLACK
                if (sibling->right->color == BLACK &&
                    sibling->left->color == BLACK) {

                    if (sibling != NIL)
                        sibling->color = RED;

                    x = x->parent;
                }
                else {

                    // Case 3: Far child BLACK
                    if (sibling->left->color == BLACK) {

                        sibling->right->color = BLACK;
                        sibling->color = RED;

                        left_rotate(sibling);

                        sibling = x->parent->left;
                    }

                    // Case 4: Far child RED
                    sibling->color = x->parent->color;

                    x->parent->color = BLACK;
                    sibling->left->color = BLACK;

                    right_rotate(x->parent);

                    x = root;
                }
            }
        }

        x->color = BLACK;
    }


    // =====================================================
    // REMOVE
    // =====================================================

    void remove_impl(int value) {

        Node* z = search_node(value);

        if (z == NIL)
            return;

        // Node contains multiple values:
        // Only remove the value, no RB fixup needed.
        if (z->size > 1) {
            z->remove_value(value);
            return;
        }

        // Node contains only one value:
        // Structural Red-Black deletion.

        Node* y = z;
        Node* x;

        std::uint8_t original_color = y->color;

        if (z->left == NIL) {

            x = z->right;

            transplant(z, z->right);
        }
        else if (z->right == NIL) {

            x = z->left;

            transplant(z, z->left);
        }
        else {

            // Find successor
            y = minimum(z->right);

            original_color = y->color;

            x = y->right;

            if (y->parent == z) {

                x->parent = y;
            }
            else {

                transplant(y, y->right);

                y->right = z->right;
                y->right->parent = y;
            }

            transplant(z, y);

            y->left = z->left;
            y->left->parent = y;

            y->color = z->color;
        }

        delete z;

        if (original_color == BLACK)
            delete_fixup(x);

        if (root != NIL)
            root->color = BLACK;

        NIL->parent = NIL;
    }


    // =====================================================
    // CLEAR
    // =====================================================

    void clear(Node* node) {

        if (node == NIL)
            return;

        clear(node->left);
        clear(node->right);

        delete node;
    }


    // =====================================================
    // PRINT
    // =====================================================

    void print(Node* node) const {

        if (node == NIL)
            return;

        std::cout << "[";

        for (std::uint8_t i = 0; i < node->size; ++i) {

            std::cout << node->values[i];

            if (i + 1 < node->size)
                std::cout << " ";
        }

        std::cout << "] ";

        std::cout << (node->color == RED ? "RED" : "BLACK");

        std::cout << " min=" << node->min_value;
        std::cout << " max=" << node->max_value;

        std::cout << "\n";

        print(node->left);
        print(node->right);
    }


public:

    // =====================================================
    // CONSTRUCTOR
    // =====================================================

    RBTree() {

        NIL = new Node(0, BLACK, nullptr);

        NIL->left = NIL;
        NIL->right = NIL;
        NIL->parent = NIL;

        root = NIL;
    }


    // =====================================================
    // DESTRUCTOR
    // =====================================================

    ~RBTree() {

        clear(root);

        delete NIL;
    }

    // =====================================================
    // PUBLIC INTERFACE
    // =====================================================

    void insert(int value) {
        insert_impl(value);
    }

    void remove(int value) {
        remove_impl(value);
    }

    bool search(int value) const {
        return search_node(value) != NIL;
    }

    void print() const {

        std::cout << "-----------------\n";

        print(root);
    }


    // =====================================================
    // NODE LAYOUT TEST
    // =====================================================

    void test_node_layout() {

        std::cout << "===== NODE LAYOUT TEST =====\n\n";

        std::cout << "sizeof(Node):  "
                  << sizeof(Node) << " bytes\n";

        std::cout << "alignof(Node): "
                  << alignof(Node) << " bytes\n\n";

        Node* node = new Node(40, RED, NIL);

        std::uintptr_t address =
            reinterpret_cast<std::uintptr_t>(node);

        std::uintptr_t values_address =
            reinterpret_cast<std::uintptr_t>(&node->values);

        std::cout << "Node address:   "
                  << static_cast<void*>(node) << "\n";

        std::cout << "Values address: "
                  << static_cast<void*>(&node->values) << "\n";

        std::cout << "Node alignment remainder: "
                  << address % 64 << "\n";

        std::cout << "Values alignment remainder: "
                  << values_address % 64 << "\n\n";

        assert(address % 64 == 0);
        assert(values_address % 64 == 0);

        std::cout << "===== TEST PASSED =====\n";

        delete node;
    }

};

}