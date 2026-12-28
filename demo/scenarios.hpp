#ifndef GYX_DEMO_SCENARIOS_HPP
#define GYX_DEMO_SCENARIOS_HPP

#include <initializer_list>

namespace gyx_demo
{
    enum class scenario_operation
    {
        insert,
        erase
    };

    struct scenario_definition
    {
        const char *id;
        const char *category;
        const char *title;
        const char *description;
        std::initializer_list<int> setup;
        scenario_operation operation;
        int value;
    };

    inline const scenario_definition scenarios[] = {
        {"insert-ll", "插入修复", "LL：左左", "新节点与父节点都在祖父的左侧，执行一次右旋并调整颜色。", {10, 5}, scenario_operation::insert, 1},
        {"insert-rr", "插入修复", "RR：右右", "新节点与父节点都在祖父的右侧，执行一次左旋并调整颜色。", {10, 15}, scenario_operation::insert, 20},
        {"insert-lr", "插入修复", "LR：左右", "新节点在父节点右侧、父节点在祖父左侧，先左旋再右旋。", {10, 5}, scenario_operation::insert, 7},
        {"insert-rl", "插入修复", "RL：右左", "新节点在父节点左侧、父节点在祖父右侧，先右旋再左旋。", {10, 15}, scenario_operation::insert, 13},
        {"insert-uncle-red", "插入修复", "红叔叔：变色", "父节点与叔叔均为红色，父节点和叔叔变黑、祖父变红，再向上检查。", {10, 5, 15}, scenario_operation::insert, 1},

        {"erase-degree-0", "删除策略", "度为 0：删除叶节点", "删除红色叶节点，不需要黑高修复。", {10, 5}, scenario_operation::erase, 5},
        {"erase-degree-1", "删除策略", "度为 1：子节点接替", "删除只有一个红色孩子的黑节点，由孩子接替并染黑。", {10, 5, 15, 1}, scenario_operation::erase, 5},
        {"erase-degree-2", "删除策略", "度为 2：前驱替换", "删除有两个孩子的根节点，将前驱节点移到待删位置后继续删除。", {10, 5, 15}, scenario_operation::erase, 10},

        {"delete-outer-right", "删除修复", "黑兄弟：右侧外侄为红", "待修复位置在左侧，兄弟为黑色且右侧外侄为红，左旋父节点。", {10, 15, 5, 20, 11}, scenario_operation::erase, 5},
        {"delete-outer-left", "删除修复", "黑兄弟：左侧外侄为红", "待修复位置在右侧，兄弟为黑色且左侧外侄为红，右旋父节点。", {3, 21, 2, 23, 13, 4}, scenario_operation::erase, 23},
        {"delete-inner-right", "删除修复", "黑兄弟：右侧内侄为红", "兄弟在右且内侄为红，先旋转兄弟，再旋转父节点完成修复。", {7, 21, 1, 11}, scenario_operation::erase, 1},
        {"delete-inner-left", "删除修复", "黑兄弟：左侧内侄为红", "兄弟在左且内侄为红，先旋转兄弟，再旋转父节点完成修复。", {7, 10, 19, 18, 16, 11, 5, 21, 6, 8, 17, 14}, scenario_operation::erase, 17},
        {"delete-red-parent", "删除修复", "无红侄：父节点为红", "兄弟与侄子均为黑色，父节点为红；兄弟变红、父节点变黑即可。", {18, 16, 5, 11, 4, 7, 6, 20, 14}, scenario_operation::erase, 4},
        {"delete-black-parent", "删除修复", "无红侄：父节点为黑", "兄弟与侄子均为黑色，父节点也为黑；兄弟变红后将黑高缺失向上传递。", {19, 6, 9, 7, 1, 21, 23, 20, 16, 13, 14, 0}, scenario_operation::erase, 23},
        {"delete-red-sibling", "删除修复", "红兄弟", "兄弟为红色，先旋转父节点并交换父、兄弟颜色，再按黑兄弟情况继续。", {3, 21, 2, 23, 13, 4}, scenario_operation::erase, 2},
    };
}

#endif
