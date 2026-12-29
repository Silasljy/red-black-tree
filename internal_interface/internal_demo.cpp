#include "red_black_tree.hpp"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
    using tree_type = gyx::red_black_tree<int>;

    void write_console_text(std::ostream &stream, const std::string &text)
    {
#ifdef _WIN32
        const DWORD standard_handle =
            (&stream == &std::cerr || &stream == &std::clog) ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE;
        const HANDLE output = GetStdHandle(standard_handle);
        DWORD mode = 0;
        if (output != INVALID_HANDLE_VALUE && GetConsoleMode(output, &mode))
        {
            const int wide_length = MultiByteToWideChar(
                CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
            if (wide_length == 0)
            {
                throw std::runtime_error("Unable to decode UTF-8 console text.");
            }

            std::wstring wide_text(static_cast<std::size_t>(wide_length), L'\0');
            if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                                    static_cast<int>(text.size()), wide_text.data(), wide_length) == 0)
            {
                throw std::runtime_error("Unable to decode UTF-8 console text.");
            }

            DWORD written = 0;
            if (!WriteConsoleW(output, wide_text.data(), static_cast<DWORD>(wide_text.size()),
                               &written, nullptr) ||
                written != wide_text.size())
            {
                throw std::runtime_error("Unable to write console text.");
            }
            return;
        }
#endif
        stream << text;
        stream.flush();
        if (!stream)
        {
            throw std::runtime_error("Unable to write output stream.");
        }
    }

    std::string tree_root_json(const tree_type &tree)
    {
        std::ostringstream out;
        if (tree.root == tree.nil)
        {
            out << "null";
            return out.str();
        }

        const auto append_node = [&out, &tree](const auto &self, const gyx::rbt_base_node *node) -> void
        {
            if (node == tree.nil)
            {
                out << "null";
                return;
            }

            const auto *value_node = static_cast<const tree_type::node_type *>(node);
            out << "{\"key\":" << value_node->val
                << ",\"color\":\"" << (node->is_red ? "red" : "black")
                << "\",\"left\":";
            self(self, node->left_);
            out << ",\"right\":";
            self(self, node->right_);
            out << '}';
        };
        append_node(append_node, tree.root);
        return out.str();
    }

    std::string description_for(const char *action, const gyx::rbt_base_node *focus,
                                const tree_type &tree)
    {
        std::string value;
        if (focus != nullptr && focus != tree.nil)
        {
            value = std::to_string(static_cast<const tree_type::node_type *>(focus)->val);
        }

        const std::string name(action);
        if (name == "visit") return "查找路径经过节点 " + value;
        if (name == "found") return "找到节点 " + value;
        if (name == "not-found") return "未找到目标节点";
        if (name == "insert") return "插入节点 " + value;
        if (name == "recolor")
        {
            return "节点 " + value + (focus->is_red ? " 染红" : " 染黑");
        }
        if (name == "rotate-left") return "左旋，节点 " + value + " 提升";
        if (name == "rotate-right") return "右旋，节点 " + value + " 提升";
        if (name == "insert-case-ll") return "插入修复 LL：左左情况";
        if (name == "insert-case-rr") return "插入修复 RR：右右情况";
        if (name == "insert-case-lr") return "插入修复 LR：左右情况";
        if (name == "insert-case-rl") return "插入修复 RL：右左情况";
        if (name == "insert-case-uncle-red") return "插入修复：叔叔节点为红色，调整颜色";
        if (name == "erase-degree-0") return "删除度为 0 的叶节点 " + value;
        if (name == "erase-degree-1") return "删除度为 1 的节点 " + value + "，由子节点接替";
        if (name == "erase-degree-2") return "删除度为 2 的节点 " + value + "，使用前驱节点替换";
        if (name == "delete-case-outer-red-right") return "删除修复：黑兄弟的右侧外侄为红";
        if (name == "delete-case-outer-red-left") return "删除修复：黑兄弟的左侧外侄为红";
        if (name == "delete-case-inner-red-right") return "删除修复：黑兄弟的右侧内侄为红";
        if (name == "delete-case-inner-red-left") return "删除修复：黑兄弟的左侧内侄为红";
        if (name == "delete-case-red-parent-no-red-nephews") return "删除修复：无红侄，父节点为红";
        if (name == "delete-case-black-parent-no-red-nephews") return "删除修复：无红侄，父节点为黑，黑高缺失向上传递";
        if (name == "delete-case-red-sibling") return "删除修复：兄弟节点为红，先旋转并调整颜色";
        if (name == "replace") return "子节点 " + value + " 接替被删除节点";
        if (name == "swap") return "被删除节点与前驱节点 " + value + " 交换位置";
        if (name == "erase") return value.empty() ? "删除节点完成" : "删除节点完成，检查节点 " + value;
        if (name == "clear") return "清空红黑树";
        return "红黑树状态变化：" + name;
    }

    void write_event(std::ofstream &output, const char *type, const tree_type &tree,
                     const std::string &description)
    {
        output << "{\"type\":\"" << type
               << "\",\"root\":" << tree_root_json(tree)
               << ",\"description\":\"" << description << "\"}\n";
        output.flush();
        if (!output)
        {
            throw std::runtime_error("无法写入 tree.json");
        }
    }

    bool parse_integer(const std::string &text, int &value)
    {
        if (text.empty())
        {
            return false;
        }
        const char *begin = text.data();
        const char *end = begin + text.size();
        const auto result = std::from_chars(begin, end, value);
        return result.ec == std::errc{} && result.ptr == end;
    }

    bool start_command_file(const std::filesystem::path &path, std::ofstream &output)
    {
        output.close();
        output.clear();
        output.open(path, std::ios::out | std::ios::trunc);
        return output.is_open();
    }
}

int main(int, char **argv)
{
    try
    {
        const auto executable_path = std::filesystem::absolute(argv[0]);
        const auto output_path = executable_path.parent_path() / "tree.json";
        std::ofstream output;
        tree_type tree;

        tree.set_trace_callback([&output](const tree_type &observed, const char *action,
                                          const gyx::rbt_base_node *focus)
                                {
                                    if (output.is_open())
                                    {
                                        write_event(output, "step", observed,
                                                    description_for(action, focus, observed));
                                    }
                                });

        write_console_text(std::cout, "红黑树命令行接口。输入 insert <整数>、erase <整数>、show 或 quit。\n");
        std::string line;
        while (std::getline(std::cin, line))
        {
            std::istringstream input(line);
            std::string command;
            std::string argument;
            std::string extra;
            if (!(input >> command))
            {
                continue;
            }

            if (command == "quit" || command == "exit")
            {
                break;
            }
            if (command != "show" && command != "insert" && command != "erase")
            {
                write_console_text(std::cerr, "未知命令。可用命令：insert <整数>、erase <整数>、show、quit。\n");
                continue;
            }

            int value = 0;
            if (command == "show")
            {
                if (input >> argument)
                {
                    write_console_text(std::cerr, "show 命令不需要参数。\n");
                    continue;
                }
                if (!start_command_file(output_path, output))
                {
                    write_console_text(std::cerr, "无法创建 tree.json。\n");
                    continue;
                }
                write_event(output, "done", tree, "显示当前红黑树");
                continue;
            }

            if (!(input >> argument) || (input >> extra) || !parse_integer(argument, value))
            {
                write_console_text(std::cerr, "请输入有效命令：insert <32 位整数> 或 erase <32 位整数>。\n");
                continue;
            }
            if (!start_command_file(output_path, output))
            {
                write_console_text(std::cerr, "无法创建 tree.json。\n");
                continue;
            }

            if (command == "insert")
            {
                const bool inserted = tree.insert(value).second;
                write_event(output, "done", tree,
                            inserted ? "插入操作完成：" + std::to_string(value)
                                     : "插入未执行，节点已存在：" + std::to_string(value));
            }
            else
            {
                const bool erased = tree.erase(value) != 0;
                write_event(output, "done", tree,
                            erased ? "删除操作完成：" + std::to_string(value)
                                   : "删除未执行，未找到节点：" + std::to_string(value));
            }
        }

        output.close();
        return 0;
    }
    catch (const std::exception &error)
    {
        write_console_text(std::cerr, std::string(error.what()) + '\n');
        return 1;
    }
}
