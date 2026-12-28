#ifndef GYX_DEMO_TREE_SNAPSHOT_HPP
#define GYX_DEMO_TREE_SNAPSHOT_HPP

#include "web/red_black_tree.hpp"
#include <sstream>
#include <string>

namespace gyx_demo
{
    inline void append_node_json(std::ostringstream &out,
                                 const gyx::rbt_base_node *node,
                                 const gyx::rbt_base_node *nil)
    {
        if (node == nil)
        {
            out << "null";
            return;
        }

        const auto *value_node = static_cast<const gyx::RBTnode<int> *>(node);
        out << "{\"key\":" << value_node->val
            << ",\"color\":\"" << (node->is_red ? "red" : "black")
            << "\",\"left\":";
        append_node_json(out, node->left_, nil);
        out << ",\"right\":";
        append_node_json(out, node->right_, nil);
        out << '}';
    }

    inline std::string tree_snapshot_json(const gyx::red_black_tree<int> &tree)
    {
        std::ostringstream out;
        out << "{\"size\":" << tree.size() << ",\"root\":";
        append_node_json(out, tree.root, tree.nil);
        out << '}';
        return out.str();
    }
}

#endif
