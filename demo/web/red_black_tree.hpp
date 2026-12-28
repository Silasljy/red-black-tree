#ifndef GYX_MY_STL_RED_BLACK_TREE_HPP
#define GYX_MY_STL_RED_BLACK_TREE_HPP

#include "../../include/utility.hpp"
#include "../../include/pair.hpp"
#include <cstddef>
#include "../../include/tree_traverse.hpp"
#include <iterator> //使用迭代器标签，便于使用标准方法操作迭代器
#include "../../include/vector.hpp"
#include <cmath>
#include <functional>

namespace gyx
{
    struct rbt_base_node // 基础节点，只有left等位置域以及颜色域。且是非模板类，这就避免了对每一种类型都实例化一系列算法
    {
        bool is_red;            // 是否是红节点
        rbt_base_node *left_;   // 左孩子
        rbt_base_node *right_;  // 右孩子
        rbt_base_node *father_; // 父节点

        rbt_base_node *left() { return left_; }
        rbt_base_node *right() { return right_; }
        rbt_base_node *father() { return father_; }

        rbt_base_node(bool is_r = true, rbt_base_node *l = nullptr, rbt_base_node *r = nullptr, rbt_base_node *f = nullptr)
            : is_red(is_r), left_(l), right_(r), father_(f) {}
    };

    template <typename T>
    struct RBTnode : public rbt_base_node
    {
        T val; // 值

        RBTnode(const T &v, bool is_r = true, rbt_base_node *l = nullptr, rbt_base_node *r = nullptr, rbt_base_node *f = nullptr)
            : rbt_base_node(is_r, l, r, f), val(v) {}

        RBTnode(T &&v, bool is_r = true, rbt_base_node *l = nullptr, rbt_base_node *r = nullptr, rbt_base_node *f = nullptr)
            : rbt_base_node(is_r, l, r, f), val(gyx::move(v)) {}

        template <typename... Args>
        RBTnode(bool is_r, rbt_base_node *l, rbt_base_node *r, rbt_base_node *f, Args &&...args)
            : rbt_base_node(is_r, l, r, f), val(std::forward<Args>(args)...) {}
    };

    template <typename T, typename Cmp = less<>>
    class red_black_tree
    {
    public:
        using trace_callback_type = std::function<void(const red_black_tree &, const char *, const rbt_base_node *)>;
        using node_type = RBTnode<T>;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using value_type = T;
        using reference = T &;
        using const_reference = const T &;
        using pointer = T *;
        using const_pointer = const T *;

    public:
        rbt_base_node *nil;  // 哨兵叶子空节点，所有叶子共用，只有is_red字段有用，规定为黑色
        rbt_base_node *root; // 根节点，规定为黑色
        rbt_base_node *min_; // 最小节点，便于O(1)复杂度取begin()
        rbt_base_node *max_; // 最大节点，便于O(1)复杂度实现end()--
        size_t size_;
        Cmp cmp; // 比较器。树的查找和删除函数是模板函数，支持键值对按key查找/删除，因此cmp必须能支持key和键值对的比较

    private:
        trace_callback_type trace_callback_;

        void emit_trace(const char *action, const rbt_base_node *focus = nullptr) const
        {
            if (trace_callback_)
            {
                trace_callback_(*this, action, focus);
            }
        }

        void set_color(rbt_base_node *node, bool is_red)
        {
            if (node != nil && node->is_red != is_red)
            {
                node->is_red = is_red;
                emit_trace("recolor", node);
            }
        }

        void right_rotate(rbt_base_node *nd) // 右旋操作,变成左孩子的右孩子
        {
            rbt_base_node *lft_child = nd->left_;
            nd->left_ = lft_child->right_;
            if (lft_child->right_ != nil) // 防止污染nil节点
            {
                lft_child->right_->father_ = nd;
            }
            lft_child->right_ = nd;
            lft_child->father_ = nd->father_;
            if (nd->father_ == nil) // nd原为根，旋转后根要修改
            {
                root = lft_child;
            }
            else if (nd->father_->left_ == nd) // nd原来是左孩子
            {
                nd->father_->left_ = lft_child;
            }
            else // nd原来是右孩子
            {
                nd->father_->right_ = lft_child;
            }
            nd->father_ = lft_child;
            emit_trace("rotate-right", lft_child);
        }

        void left_rotate(rbt_base_node *nd) // 左旋操作,变成右孩子的左孩子
        {
            rbt_base_node *rht_child = nd->right_;
            nd->right_ = rht_child->left_;
            if (rht_child->left_ != nil) // 防止污染nil节点
            {
                rht_child->left_->father_ = nd;
            }
            rht_child->left_ = nd;
            rht_child->father_ = nd->father_;
            if (nd->father_ == nil) // nd原为根，旋转后根要修改
            {
                root = rht_child;
            }
            else if (nd->father_->left_ == nd) // nd原来是左孩子
            {
                nd->father_->left_ = rht_child;
            }
            else // nd原来是右孩子
            {
                nd->father_->right_ = rht_child;
            }
            nd->father_ = rht_child;
            emit_trace("rotate-left", rht_child);
        }

        void insert_fix(rbt_base_node *pos) // 修正插入导致的红红相邻问题,pos应该是一个红色的节点
        {
            rbt_base_node *dad = pos->father_;
            if (dad == nil) // 如果当前节点是根，要保证是黑的
            {
                set_color(pos, false);
                return;
            }
            else if (!dad->is_red) // 如果父节点是黑的，没有问题
            {
                return;
            }
            else // 父节点是红的，此时违反了两红不相邻的性质。同时由于根是黑的，所以父节点不可能为根，所以祖父节点存在，uncle存在
            {
                rbt_base_node *grandpa = dad->father_;                                // 祖父
                bool pos_is_lft = dad->left_ == pos;                                  // 当前节点是不是父节点的左孩子
                bool dad_is_lft = grandpa->left_ == dad;                              // 父节点是不是祖父的左孩子
                rbt_base_node *uncle = dad_is_lft ? grandpa->right_ : grandpa->left_; // 叔叔，nil也视为黑色节点

                if (uncle->is_red) // 如果叔叔为红色，只需让父和叔染成黑色，祖父染成红色，使得黑高平衡
                {
                    emit_trace("insert-case-uncle-red", pos);
                    set_color(uncle, false);
                    set_color(dad, false);
                    set_color(grandpa, true);
                    insert_fix(grandpa); // grandpa变成了红色，可能又会破坏更高层，因此需要递归检查/修正grandpa
                }
                else if (dad_is_lft && pos_is_lft) // uncle黑，且是左左插入
                {
                    emit_trace("insert-case-ll", pos);
                    right_rotate(grandpa); // 对grandpa右旋
                    set_color(dad, false);
                    set_color(grandpa, true); // dad染黑，grandpa染红
                    return;                 // 由于旋转后,根变成了dad且染成了黑色，不会影响更高层，直接结束
                }
                else if (!dad_is_lft && !pos_is_lft) // 右右插入，思路同上
                {
                    emit_trace("insert-case-rr", pos);
                    left_rotate(grandpa);
                    set_color(dad, false);
                    set_color(grandpa, true);
                    return;
                }
                else if (dad_is_lft && !pos_is_lft) // 左右插入，让dad左旋，然后就变成了左左插入的情况，只是dad和pos互换
                {
                    emit_trace("insert-case-lr", pos);
                    left_rotate(dad);
                    /*下面的就是LL插入的处理*/
                    right_rotate(grandpa);
                    set_color(pos, false);
                    set_color(grandpa, true);
                    return;
                }
                else // 右左插入，让dad右旋，然后就变成了右右插入的情况，只是dad和pos互换
                {
                    emit_trace("insert-case-rl", pos);
                    right_rotate(dad);
                    /*下面的就是RR插入的处理*/
                    left_rotate(grandpa);
                    set_color(pos, false);
                    set_color(grandpa, true);
                    return;
                }
            }
        }

        void delete_fix(rbt_base_node *pos) // 修正删除导致的黑高失衡问题，pos应该是一个黑色的节点
        {
            rbt_base_node *dad = pos->father_;
            if (dad == nil) // 到根了，无需修复，整体所有黑高都少1，仍符合性质
            {
                return;
            }
            // 当前位置黑高少1，向兄弟借一个黑高
            bool bro_is_rht = dad->left_ == pos;                            // 兄弟是不是dad的右孩子
            rbt_base_node *brother = bro_is_rht ? dad->right_ : dad->left_; // 兄弟节点，nil节点视为黑色且无红孩子

            if (!brother->is_red) // 兄弟是黑的，有可能有红孩子，这样就能补上黑高
            {
                if (bro_is_rht && brother->right_->is_red) // RR情况，需要对dad左旋
                {
                    emit_trace("delete-case-outer-red-right", brother);
                    rbt_base_node *nephew = brother->right_; // 红侄子
                    left_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    set_color(brother, dad->is_red);
                    set_color(dad, false);
                    set_color(nephew, false);
                    return;
                }
                else if (!bro_is_rht && brother->left_->is_red) // LL情况，dad右旋
                {
                    emit_trace("delete-case-outer-red-left", brother);
                    rbt_base_node *nephew = brother->left_; // 红侄子
                    right_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    set_color(brother, dad->is_red);
                    set_color(dad, false);
                    set_color(nephew, false);
                    return;
                }
                else if (bro_is_rht && brother->left_->is_red) // RL情况,先右旋一下兄弟，再染个色，变成RR情况
                {
                    emit_trace("delete-case-inner-red-right", brother);
                    // 此时bro在右边，其左孩子红，右孩子黑(右孩子红的话会被前面的if捕获)
                    rbt_base_node *nephew = brother->left_; // 红侄子
                    right_rotate(brother);
                    set_color(nephew, false); // 红侄子变黑
                    set_color(brother, true); // bro变红

                    // 此时就变成了RR情况
                    left_rotate(dad);
                    set_color(nephew, dad->is_red);
                    set_color(dad, false);
                    set_color(brother, false);
                    return;
                }
                else if (!bro_is_rht && brother->right_->is_red) // LR情况，bro左旋，染色，变成LL
                {
                    emit_trace("delete-case-inner-red-left", brother);
                    rbt_base_node *nephew = brother->right_;
                    left_rotate(brother);
                    set_color(nephew, false);
                    set_color(brother, true);

                    right_rotate(dad);
                    set_color(nephew, dad->is_red);
                    set_color(dad, false);
                    set_color(brother, false);
                    return;
                }
                else // 兄弟没有红孩子，也就是说兄弟和侄子们都是黑的
                {
                    if (dad->is_red) // 如果父亲是红色，直接把兄弟变红，然后父亲变黑，便可平衡黑高
                    {
                        emit_trace("delete-case-red-parent-no-red-nephews", dad);
                        set_color(brother, true);
                        set_color(dad, false);
                        return;
                    }
                    else // 父亲是黑色，这下真没招了，没有红色能补黑高了，只能先平衡兄弟之间的黑高，然后交给上层去补
                    {
                        emit_trace("delete-case-black-parent-no-red-nephews", dad);
                        // 把兄弟变红，这样左右黑高都平衡，但是总体上看，从父亲开始的子树的黑高比其他要少1，需要继续修复父亲
                        set_color(brother, true);
                        delete_fix(dad);
                        // 其实父亲红和黑可以合并成一个逻辑，就是兄弟变红，然后继续修复父亲，只不过需要多一个判断:
                        // 如果pos是红节点，变黑即可(红变黑自然可以让这个子树黑高+1)
                    }
                }
            }
            else // 兄弟是红的,对dad做一个旋转，并交换dad和兄弟的颜色，此时又变成了兄弟黑的情况了
            {
                emit_trace("delete-case-red-sibling", brother);
                if (bro_is_rht) // 兄弟在右边，对dad左旋
                {
                    left_rotate(dad);
                }
                else // 兄弟在左，对dad右旋
                {
                    right_rotate(dad);
                }
                set_color(brother, dad->is_red);
                set_color(dad, true);
                // 此时又变成了兄弟黑的情况，递归一下吧
                delete_fix(pos);
            }
        }

        template <typename K>
        pair<rbt_base_node *, rbt_base_node *> find_val_impl(const K &v) const // 查找值，返回pair<cur,prev>，如果没找到，cur指针应为nil
        {
            rbt_base_node *prev = nil;
            rbt_base_node *cur = root;
            while (cur != nil)
            {
                emit_trace("visit", cur);
                if (cmp(static_cast<node_type *>(cur)->val, v)) // 向右
                {
                    prev = cur;
                    cur = cur->right_;
                }
                else if (cmp(v, static_cast<node_type *>(cur)->val)) // 向左
                {
                    prev = cur;
                    cur = cur->left_;
                }
                else // 找到了
                {
                    emit_trace("found", cur);
                    break;
                }
            }
            if (cur == nil)
            {
                emit_trace("not-found");
            }
            return pair<rbt_base_node *, rbt_base_node *>(cur, prev);
        }

        pair<rbt_base_node *, bool> insert_impl(const T &v) // 插入一个节点，返回pair<节点指针,是否成功插入>，如果该值已存在，则不覆盖
        {
            if (size_ == 0) // 对空树插入特判，变成单根树
            {
                root = new node_type(v, false, nil, nil, nil);
                min_ = root;
                max_ = root;
                size_ = 1;
                emit_trace("insert", root);
                return pair<rbt_base_node *, bool>(root, true);
            }
            pair<rbt_base_node *, rbt_base_node *> p = find_val_impl(v);
            if (p.first != nil) // 找到了，直接返回
            {
                return pair<rbt_base_node *, bool>(p.first, false);
            }
            else // 没找到，需要插入
            {
                rbt_base_node *pos = p.second;
                if (cmp(v, static_cast<node_type *>(pos)->val)) // 插在左边
                {
                    pos->left_ = new node_type(v, true, nil, nil, pos);
                    pos = pos->left_;
                    if (cmp(v, static_cast<node_type *>(min_)->val))
                    {
                        // 更新最小节点
                        min_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                else // 插右边
                {
                    pos->right_ = new node_type(v, true, nil, nil, pos);
                    pos = pos->right_;
                    if (cmp(static_cast<node_type *>(max_)->val, v))
                    {
                        // 更新最大节点
                        max_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                return pair<rbt_base_node *, bool>(pos, true);
            }
        }

        pair<rbt_base_node *, bool> insert_impl(T &&v) // 插入一个节点，返回pair<节点指针,是否成功插入>，如果该值已存在，则不覆盖
        {
            if (size_ == 0) // 对空树插入特判，变成单根树
            {
                root = new node_type(gyx::move(v), false, nil, nil, nil);
                min_ = root;
                max_ = root;
                size_ = 1;
                emit_trace("insert", root);
                return pair<rbt_base_node *, bool>(root, true);
            }
            pair<rbt_base_node *, rbt_base_node *> p = find_val_impl(v);
            if (p.first != nil) // 找到了，直接返回
            {
                return pair<rbt_base_node *, bool>(p.first, false);
            }
            else // 没找到，需要插入
            {
                rbt_base_node *pos = p.second;
                if (cmp(v, static_cast<node_type *>(pos)->val)) // 插在左边
                {
                    pos->left_ = new node_type(gyx::move(v), true, nil, nil, pos);
                    pos = pos->left_;
                    if (cmp(static_cast<node_type *>(pos)->val, static_cast<node_type *>(min_)->val))
                    {
                        // 更新最小节点
                        min_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                else // 插右边
                {
                    pos->right_ = new node_type(gyx::move(v), true, nil, nil, pos);
                    pos = pos->right_;
                    if (cmp(static_cast<node_type *>(max_)->val, static_cast<node_type *>(pos)->val))
                    {
                        // 更新最大节点
                        max_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                return pair<rbt_base_node *, bool>(pos, true);
            }
        }

        template <typename K, typename... Args>
        pair<rbt_base_node *, bool> try_emplace_impl(const K &v, Args &&...args) // 先根据v查找，没找到则根据args构造并插入，找到则不构造，不抛异常。返回pair<节点指针,是否成功插入>
        {
            if (size_ == 0) // 对空树插入特判，变成单根树
            {
                root = new node_type(false, nil, nil, nil, std::forward<Args>(args)...);
                min_ = root;
                max_ = root;
                size_ = 1;
                emit_trace("insert", root);
                return pair<rbt_base_node *, bool>(root, true);
            }
            pair<rbt_base_node *, rbt_base_node *> p = find_val_impl(v);
            if (p.first != nil) // 找到了，直接返回
            {
                return pair<rbt_base_node *, bool>(p.first, false);
            }
            else // 没找到，需要插入
            {
                rbt_base_node *pos = p.second;
                if (cmp(v, static_cast<node_type *>(pos)->val)) // 插在左边
                {
                    pos->left_ = new node_type(true, nil, nil, pos, std::forward<Args>(args)...);
                    pos = pos->left_;
                    if (cmp(static_cast<node_type *>(pos)->val, static_cast<node_type *>(min_)->val))
                    {
                        // 更新最小节点
                        min_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                else // 插右边
                {
                    pos->right_ = new node_type(true, nil, nil, pos, std::forward<Args>(args)...);
                    pos = pos->right_;
                    if (cmp(static_cast<node_type *>(max_)->val, static_cast<node_type *>(pos)->val))
                    {
                        // 更新最大节点
                        max_ = pos;
                    }
                    ++size_;
                    emit_trace("insert", pos);
                    insert_fix(pos);
                }
                return pair<rbt_base_node *, bool>(pos, true);
            }
        }

        void erase_ptr(rbt_base_node *pos) // 删除一个节点，接收指针
        {
            if (pos == nil) // 空节点，啥也不干
            {
                return;
            }
            int degree = (int)(pos->left_ != nil) + (int)(pos->right_ != nil);
            rbt_base_node *dad = pos->father_;
            emit_trace(degree == 0 ? "erase-degree-0" : degree == 1 ? "erase-degree-1" : "erase-degree-2", pos);

            if (degree == 1) // 待删节点有一个子树
            {
                // 如果该节点是红色，那么其孩子必然是黑色，但是这样黑高不平衡
                // 所以该节点一定是黑色，并且由于黑高限制，其只能有一个红色孩子，并且这个孩子不能有孩子
                // 直接把这个节点用孩子替代，并让孩子变黑即可
                rbt_base_node *son = (pos->left_ != nil) ? pos->left_ : pos->right_;
                if (dad == nil) // 变根
                {
                    root = son;
                    son->father_ = nil;
                    min_ = son; // 这种情况，变成单根树，自然最小节点就是根
                    max_ = son;
                    delete static_cast<node_type *>(pos);
                }
                else
                {
                    if (pos == min_) // 如果待删节点是最小节点，那么删除后下一个最小节点就是它的右孩子(此情况下它只能有一个右孩子)
                    {
                        min_ = son;
                    }
                    else if (pos == max_)
                    {
                        max_ = son;
                    }

                    if (dad->left_ == pos)
                    {
                        dad->left_ = son;
                    }
                    else
                    {
                        dad->right_ = son;
                    }
                    son->father_ = dad;
                    delete static_cast<node_type *>(pos);
                }
                size_--;
                emit_trace("replace", son);
                set_color(son, false);
            }
            else if (degree == 0) // 待删节点没有孩子
            {
                if (pos == min_) // 待删节点是最小值，且没孩子，则删除后的最小节点就是其父节点
                {
                    min_ = dad;
                }
                if (pos == max_)
                {
                    max_ = dad;
                }

                if (pos->is_red) // 如果待删节点是红节点，直接删，无需修正
                {
                    if (dad->left_ == pos)
                    {
                        dad->left_ = nil;
                    }
                    else
                    {
                        dad->right_ = nil;
                    }
                    delete static_cast<node_type *>(pos);
                    --size_;
                    emit_trace("erase", dad == nil ? nullptr : dad);
                }
                else // 待删节点是黑节点
                {
                    if (dad == nil) // 没孩子的根，说明是单节点树，直接变成空树
                    {
                        delete static_cast<node_type *>(pos);
                        root = nil;
                        size_ = 0;
                        emit_trace("erase");
                        return;
                    }

                    delete_fix(pos); // 修正黑高
                    if (pos->father_->left_ == pos)
                    {
                        pos->father_->left_ = nil;
                    }
                    else
                    {
                        pos->father_->right_ = nil;
                    }
                    delete static_cast<node_type *>(pos);
                    --size_;
                    emit_trace("erase", dad);
                }
            }
            else // 待删节点两个子树，还是和BST一个思路，替代后变成前两种删除情况。此处用左子树最大值代替
            {    // 考虑到pair<const K,V>这种不可赋值类型，swap值的思路不可行，直接把前驱节点移植到当前位置
                // 找左子树最大值，也就是待删节点的前驱节点
                rbt_base_node *prev = pos->left_;
                while (prev->right_ != nil)
                {
                    prev = prev->right_;
                }
                const bool pos_was_red = pos->is_red;
                const bool prev_was_red = prev->is_red;
                set_color(pos, prev_was_red);
                set_color(prev, pos_was_red);
                if (pos->left_ == prev) // 前驱是待删节点的左孩子，特判
                {
                    prev->father_ = pos->father_;
                    if (prev->father_ == nil)
                    {
                        root = prev;
                    }
                    else if (prev->father_->left_ == pos)
                    {
                        prev->father_->left_ = prev;
                    }
                    else
                    {
                        prev->father_->right_ = prev;
                    }
                    pos->father_ = prev;
                    pos->left_ = prev->left_;
                    if (pos->left_ != nil)
                    {
                        pos->left_->father_ = pos;
                    }
                    prev->left_ = pos;
                    prev->right_ = pos->right_;
                    if (prev->right_ != nil)
                    {
                        prev->right_->father_ = prev;
                    }
                    pos->right_ = nil;
                }
                else
                {
                    gyx::swap(pos->father_, prev->father_);
                    gyx::swap(pos->left_, prev->left_);
                    gyx::swap(pos->right_, prev->right_);
                    if (prev->father_ == nil)
                    {
                        root = prev;
                    }
                    else if (prev->father_->left_ == pos)
                    {
                        prev->father_->left_ = prev;
                    }
                    else
                    {
                        prev->father_->right_ = prev;
                    }
                    if (pos->father_->left_ == prev)
                    {
                        pos->father_->left_ = pos;
                    }
                    else
                    {
                        pos->father_->right_ = pos;
                    }
                    if (prev->left_ != nil)
                    {
                        prev->left_->father_ = prev;
                    }
                    if (prev->right_ != nil)
                    {
                        prev->right_->father_ = prev;
                    }
                    if (pos->left_ != nil)
                    {
                        pos->left_->father_ = pos;
                    }
                    if (pos->right_ != nil)
                    {
                        pos->right_->father_ = pos;
                    }
                }

                // 至此，prev和pos已经位置互换，下面再把pos删除即可
                emit_trace("swap", prev);
                erase_ptr(pos);
            }
        }

        template <typename K>
        bool erase_val(const K &v) // 删除值，返回是否成功删除(即是否找到)
        {
            auto [cur, prev] = find_val_impl(v);
            if (cur == nil) // 没找到
            {
                return false;
            }
            else
            {
                erase_ptr(cur);
                return true;
            }
        }

        template <typename K>
        rbt_base_node *lower_bound_impl(const K &v) const
        {
            rbt_base_node *cur = root;
            rbt_base_node *ret = nil; // 最近的大于等于v的节点
            // 执行一次二叉搜索，维护ret，记录最近一次符合要求的节点，最终ret中就存着lower_bound
            while (cur != nil)
            {
                if (cmp(static_cast<node_type *>(cur)->val, v)) // 当前节点值小于v，向右
                {
                    cur = cur->right_;
                }
                else // 当前节点符合要求，记录，向左
                {
                    ret = cur;
                    if (!cmp(v, static_cast<node_type *>(cur)->val)) // 相等
                    {
                        break;
                    }
                    cur = cur->left_;
                }
            }
            return ret;
        }

        template <typename K>
        rbt_base_node *upper_bound_impl(const K &v) const
        {
            rbt_base_node *cur = root;
            rbt_base_node *ret = nil; // 最近的大于v的节点
            // 执行一次二叉搜索，维护ret，记录最近一次符合要求的节点，最终ret中就存着lower_bound
            while (cur != nil)
            {
                if (cmp(v, static_cast<node_type *>(cur)->val)) // 当前节点值大于v，符合要求，记录,向左
                {
                    ret = cur;
                    cur = cur->left_;
                }
                else // v大于等于当前节点值，向右
                {
                    cur = cur->right_;
                }
            }
            return ret;
        }

        rbt_base_node *build_tree_impl(const vector<node_type *> &v, int begin_idx, int len, int cur_height, int max_height) // 从begin开始取len个组成一棵子树，返回根节点指针
        {
            if (len <= 0)
            {
                return nil;
            }
            int rht_sz = len / 2;          // 右子树规格
            int lft_sz = len - rht_sz - 1; // 左子树规格
            rbt_base_node *rt = v[begin_idx + lft_sz];
            rt->left_ = build_tree_impl(v, begin_idx, lft_sz, cur_height + 1, max_height);
            if (rt->left_ != nil)
            {
                rt->left_->father_ = rt;
            }
            rt->right_ = build_tree_impl(v, begin_idx + lft_sz + 1, rht_sz, cur_height + 1, max_height);
            if (rt->right_ != nil)
            {
                rt->right_->father_ = rt;
            }
            rt->is_red = false;           // 默认染黑
            if (cur_height == max_height) // 但是最后一层要染红
            {
                rt->is_red = true;
            }
            return rt;
        }

        void rebuild_with_node_seq(const vector<node_type *> &v) // 传入节点数组，从中提取值递增的node_type*，再重组成树
        {
            if (!v.size()) // 空树
            {
                size_ = 0;
                min_ = max_ = root = nil;
                return;
            }
            int height = static_cast<int>(std::ceil(std::log2(v.size() + 1))); // 树有几层(1_based)
            size_ = v.size();
            min_ = v.size() ? v.front() : nil;
            max_ = v.size() ? v.back() : nil;
            root = build_tree_impl(v, 0, v.size(), 1, height);
            root->is_red = false;
            root->father_ = nil;
        }

    public:
        class const_iterator; // 前向声明
        class iterator        // 迭代器
        {
        public: // typedef
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = T *;
            using reference = T &;

        private:
            friend class red_black_tree;
            rbt_base_node *ptr;
            red_black_tree *outer; // 持有外部指针，便于访问min_,max_,nil_等

        public:
            iterator() : ptr(nullptr), outer(nullptr) {}
            iterator(rbt_base_node *ptr_, red_black_tree *outer_) : ptr(ptr_), outer(outer_) {}
            iterator(const iterator &other) : ptr(other.ptr), outer(other.outer) {}
            iterator &operator=(const iterator &other)
            {
                if (this != &other)
                {
                    ptr = other.ptr;
                    outer = other.outer;
                }
                return *this;
            }

            reference operator*() const { return static_cast<node_type *>(ptr)->val; }
            pointer operator->() const { return &(operator*()); }

            iterator &operator++()
            {
                // 如果有右孩子，取右子树的最小值
                if (ptr->right_ != outer->nil)
                {
                    ptr = ptr->right_;
                    while (ptr->left_ != outer->nil)
                    {
                        ptr = ptr->left_;
                    }
                }
                else
                { // 如果没有右孩子
                    // 如果是父亲的左孩子，则取父节点
                    // 否则一直向上，直到是左孩子
                    while (ptr->father_ != outer->nil && ptr->father_->right_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            iterator operator++(int)
            {
                iterator tmp(*this);
                ++(*this);
                return tmp;
            }

            iterator &operator--()
            {
                if (ptr == outer->nil) // end()--应该得到最大节点
                {
                    ptr = outer->max_;
                }
                // 先看左子树
                else if (ptr->left_ != outer->nil)
                {
                    ptr = ptr->left_;
                    while (ptr->right_ != outer->nil)
                    {
                        ptr = ptr->right_;
                    }
                }
                else
                {
                    while (ptr->father_ != outer->nil && ptr->father_->left_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            iterator operator--(int)
            {
                iterator tmp(*this);
                --(*this);
                return tmp;
            }

            bool operator==(const iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const iterator &other) const noexcept { return ptr != other.ptr; }

            bool operator==(const const_iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const const_iterator &other) const noexcept { return ptr != other.ptr; }
        };

        class const_iterator // const迭代器
        {
        public: // typedef
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = const T *;
            using reference = const T &;

        private:
            friend class red_black_tree;
            rbt_base_node *ptr;
            const red_black_tree *outer; // 持有外部指针，便于访问min_,max_,nil_等

        public:
            const_iterator() : ptr(nullptr), outer(nullptr) {}
            const_iterator(rbt_base_node *ptr_, const red_black_tree *outer_) : ptr(ptr_), outer(outer_) {}
            const_iterator(const const_iterator &other) : ptr(other.ptr), outer(other.outer) {}
            const_iterator &operator=(const const_iterator &other)
            {
                if (this != &other)
                {
                    ptr = other.ptr;
                    outer = other.outer;
                }
                return *this;
            }

            const_iterator(const iterator &other) : ptr(other.ptr), outer(other.outer) {}

            reference operator*() const { return static_cast<const node_type *>(ptr)->val; }
            pointer operator->() const { return &(operator*()); }

            const_iterator &operator++()
            {
                // 如果有右孩子，取右子树的最小值
                if (ptr->right_ != outer->nil)
                {
                    ptr = ptr->right_;
                    while (ptr->left_ != outer->nil)
                    {
                        ptr = ptr->left_;
                    }
                }
                else
                { // 如果没有右孩子
                    // 如果是父亲的左孩子，则取父节点
                    // 否则一直向上，直到是左孩子
                    while (ptr->father_ != outer->nil && ptr->father_->right_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            const_iterator operator++(int)
            {
                const_iterator tmp(*this);
                ++(*this);
                return tmp;
            }

            const_iterator &operator--()
            {
                if (ptr == outer->nil) // end()--应该得到最大节点
                {
                    ptr = outer->max_;
                }
                // 先看左子树
                else if (ptr->left_ != outer->nil)
                {
                    ptr = ptr->left_;
                    while (ptr->right_ != outer->nil)
                    {
                        ptr = ptr->right_;
                    }
                }
                else
                {
                    while (ptr->father_ != outer->nil && ptr->father_->left_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            const_iterator operator--(int)
            {
                const_iterator tmp(*this);
                --(*this);
                return tmp;
            }

            bool operator==(const const_iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const const_iterator &other) const noexcept { return ptr != other.ptr; }
        };

        iterator begin() noexcept { return iterator(min_, this); }
        const_iterator begin() const noexcept { return const_iterator(min_, this); }
        iterator end() noexcept { return iterator(nil, this); }
        const_iterator end() const noexcept { return const_iterator(nil, this); }
        const_iterator cbegin() const noexcept { return const_iterator(min_, this); }
        const_iterator cend() const noexcept { return const_iterator(nil, this); }

        explicit red_black_tree(Cmp &&c = Cmp{}) : cmp(gyx::move(c)) // 空树
        {
            nil = new rbt_base_node(false);
            nil->left_ = nil->right_ = nil->father_ = nil;
            root = nil;
            min_ = nil;
            max_ = nil;
            size_ = 0;
        }

        explicit red_black_tree(const Cmp &c) : cmp(c) // 空树
        {
            nil = new rbt_base_node(false);
            nil->left_ = nil->right_ = nil->father_ = nil;
            root = nil;
            min_ = nil;
            max_ = nil;
            size_ = 0;
        }

        red_black_tree(const red_black_tree &other) = delete;
        red_black_tree &operator=(const red_black_tree &other) = delete;

        red_black_tree(red_black_tree &&other) : red_black_tree(other.cmp) /*移动后原迭代器失效*/
        {
            // 先利用对方比较器构造空树，再和对方交换结构字段
            gyx::swap(nil, other.nil);
            gyx::swap(root, other.root);
            gyx::swap(min_, other.min_);
            gyx::swap(max_, other.max_);
            gyx::swap(size_, other.size_);
        }

        red_black_tree &operator=(red_black_tree &&other) /*移动后原迭代器失效*/
        {
            if (this != &other)
            {
                gyx::swap(nil, other.nil);
                gyx::swap(root, other.root);
                gyx::swap(min_, other.min_);
                gyx::swap(max_, other.max_);
                gyx::swap(size_, other.size_);
                gyx::swap(cmp, other.cmp);
            }
            return *this;
        }

        ~red_black_tree()
        {
            post_order_impl_iter(root, [](rbt_base_node *pnode) -> void
                                 { delete static_cast<node_type *>(pnode); }, nil);
            delete nil;
        }

        size_type size() const noexcept { return size_; }
        bool empty() const noexcept { return size_ == 0; }
        void set_trace_callback(trace_callback_type callback) { trace_callback_ = gyx::move(callback); }

        size_type clear() // 清空，返回节点个数
        {
            size_t n = size_;
            post_order_impl_iter(root, [](rbt_base_node *pnode) -> void
                                 { delete static_cast<node_type *>(pnode); }, nil);
            min_ = max_ = root = nil;
            size_ = 0;
            if (n != 0)
            {
                emit_trace("clear");
            }
            return n;
        }

        Cmp comp() const { return cmp; }

        template <typename K>
        iterator find(const K &v) { return iterator(find_val_impl(v).first, this); } // 查找，返回对应迭代器，找不到返回end()
        template <typename K>
        const_iterator find(const K &v) const { return const_iterator(find_val_impl(v).first, this); } // 查找，返回对应迭代器，找不到返回end()
        template <typename K>
        bool contains(const K &v) const { return find(v) != end(); } // 是否找到
        template <typename K>
        iterator lower_bound(const K &v) { return iterator(lower_bound_impl(v), this); } // 第一个大于等于v的元素对应的迭代器
        template <typename K>
        const_iterator lower_bound(const K &v) const { return const_iterator(lower_bound_impl(v), this); } // 第一个大于等于v的元素对应的迭代器
        template <typename K>
        iterator upper_bound(const K &v) { return iterator(upper_bound_impl(v), this); } // 第一个大于v的元素对应的迭代器
        template <typename K>
        const_iterator upper_bound(const K &v) const { return const_iterator(upper_bound_impl(v), this); } // 第一个大于v的元素对应的迭代器

        pair<iterator, bool> insert(const T &v)
        {
            auto p = insert_impl(v);
            return pair<iterator, bool>(iterator(p.first, this), p.second);
        }

        pair<iterator, bool> insert(T &&v)
        {
            auto p = insert_impl(gyx::move(v));
            return pair<iterator, bool>(iterator(p.first, this), p.second);
        }

        template <typename K, typename... Args>
        pair<iterator, bool> try_emplace(const K &key, Args &&...args)
        {
            auto p = try_emplace_impl(key, std::forward<Args>(args)...);
            return pair<iterator, bool>(iterator(p.first, this), p.second);
        }

        iterator erase(const_iterator pos) // 删除节点，返回后继节点的迭代器
        {
            iterator ret = iterator(pos.ptr, this);
            ret++; // 被删节点的后继
            // 为什么可以在接口层这么操作？
            // 当删除度为0或1的节点时，显然不会引起其他节点地址的变化，后继节点的地址在删前删后不变
            // 当删除度为2的节点时，将前驱节点与待删节点位置互换后删除待删节点，还是不会引起其他节点地址的变化
            erase_ptr(pos.ptr);
            return ret;
        }

        iterator erase(const_iterator first, const_iterator last) // 删除区间，返回last
        {
            while (first != last)
            {
                first = erase(first);
            }
            return iterator(last.ptr, this);
        }

        template <typename K, typename = enable_if_t<!is_same_v<K, const_iterator> && !is_same_v<K, iterator>>>
        size_type erase(const K &v) // 按值删除，返回删掉的个数(0/1)
        {
            return erase_val(v);
        }

        void merge_with(red_black_tree &other) // 与另一棵红黑树合并,要求调用者保证两棵树类型相同且使用同一种比较策略。对于本树中已存在的元素，不再合并，而是留在另一棵树中
        {
            if (this == &other) // 万万不可自合并
            {
                return;
            }
            if (!other.size_) // 对方是空树，直接return
            {
                return;
            }
            list<node_type *> seq1; // 当前树的递增序列
            list<node_type *> seq2; // 对方的递增序列
            in_order_impl_iter(root, [&seq1](rbt_base_node *nd) -> void
                               { seq1.push_back(static_cast<node_type *>(nd)); }, nil);
            in_order_impl_iter(other.root, [&seq2](rbt_base_node *nd) -> void
                               { seq2.push_back(static_cast<node_type *>(nd)); }, other.nil);

            auto cur1 = seq1.begin();
            auto cur2 = seq2.begin();
            while (cur2 != seq2.end())
            {
                if (cur1 == seq1.end() || cmp((*cur2)->val, (*cur1)->val)) // 将序列2当前值插入
                {
                    cur1 = seq1.insert(cur1, *cur2);
                    cur2 = seq2.erase(cur2);
                }
                else if (cmp((*cur1)->val, (*cur2)->val)) // 移动cur1寻找合适位置
                {
                    ++cur1;
                }
                else // 相同值，应保留在序列2
                {
                    ++cur2;
                }
            }
            // 现在，seq1与seq2分别为两棵树的最终元素，此时应该调用重构函数来重构这两棵树
            vector<node_type *> v1(seq1.begin(), seq1.end());
            vector<node_type *> v2(seq2.begin(), seq2.end()); // 使用vector便于随机访问
            rebuild_with_node_seq(v1);
            other.rebuild_with_node_seq(v2);
        }
    };

} // namespace gyx

#endif
