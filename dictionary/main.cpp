#include "Dictionary.h"
#include <iostream>
#include <cstring>
using namespace std;

void showMenu()
{
    cout << "        英汉词典系统\n"
         << "       English Dictionary\n"
         << "          Version 1.0\n"
         << "==============================\n"
         << "1. 添加单词\n"
         << "2. 删除单词\n"
         << "3. 查询单词\n"
         << "4. 修改释义\n"
         << "5. 展示词典\n"
         << "6. 导入词典\n"
         << "7. 保存词典\n"
         << "8. 合并词典\n"
         << "0. 退出系统\n"
         << "==============================\n"
         << "请输入您的选择：";
}
bool readText(char *buffer, streamsize size)
{
    if (!cin.getline(buffer, size))
    {
        if (!cin.eof())
        {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "输入过长，请重试。\n";
        }
        return false;
    }
    if (strspn(buffer, " \t") == strlen(buffer))
    {
        cout << "输入不能为空。\n";
        return false;
    }
    return true;
}

int main()
{
    Dictionary dict;
    int choice;
    Word word;
    Meaning meaning;

    while (true)
    {
        showMenu();
        char input[32];
        if (!readText(input, sizeof(input)))
        {
            if (cin.eof())
                return 0;
            continue;
        }
        if (input[1] != '\0' || input[0] < '0' || input[0] > '8')
        {
            cout << "无效选项，请重新输入。\n";
            continue;
        }
        choice = input[0] - '0';
        switch (choice)
        {
        case 1:
            cout << "请输入要添加的英文单词：";
            if (!readText(word.text, sizeof(word.text)))
                break;
            cout << "请输入中文释义：";
            if (!readText(meaning.text, sizeof(meaning.text)))
                break;
            cout << (dict.addWord(word, meaning) ? "添加成功。\n" : "单词已存在。\n");
            break;
        case 2:
            cout << "请输入要删除的英文单词：";
            if (!readText(word.text, sizeof(word.text)))
                break;
            cout << (dict.deleteWord(word) ? "删除成功。\n" : "单词不存在。\n");
            break;
        case 3:
            cout << "请输入要查询的英文单词：";
            if (!readText(word.text, sizeof(word.text)))
                break;
            cout << (dict.searchWord(word, meaning) ? meaning.text : "单词不存在。") << '\n';
            break;
        case 4:
            cout << "请输入要修改的英文单词：";
            if (!readText(word.text, sizeof(word.text)))
                break;
            if (!dict.searchWord(word, meaning))
            {
                cout << "单词不存在。\n";
                break;
            }
            cout << "当前释义：" << meaning.text << '\n';
            cout << "请输入新的中文释义：";
            if (!readText(meaning.text, sizeof(meaning.text)))
                break;
            cout << (dict.updateWord(word, meaning) ? "修改成功。\n" : "单词不存在。\n");
            break;
        case 5:
            dict.showWords();
            cout << "词条总数：" << dict.getSize() << '\n';
            break;
        case 6:
            cout << (dict.loadFile("dictionary.txt") ? "导入成功！\n" : "导入失败！\n");
            break;
        case 7:
            if (dict.getSize() == 0)
            {
                cout << "当前词典为空，是否要继续保存？（y/n）:";
                if (!readText(input, sizeof(input)))
                    break;
                if (input[1] != '\0' || (input[0] != 'y' && input[0] != 'Y'))
                {
                    cout << "已取消保存。\n";
                    break;
                }
            }
            cout << (dict.saveFile("dictionary.txt") ? "保存成功！\n" : "保存失败！\n");
            break;
        case 8:
        {
            Dictionary other;
            if (!other.loadFile("other.txt"))
            {
                cout << "导入失败！\n";
                break;
            }
            cout << "导入成功！\n";
            dict.mergeDictionary(other);
            cout << "第一词典词条总数：" << dict.getSize() << '\n';
            cout << "第二词典词条总数变为：" << other.getSize() << '\n';
        }
        break;
        case 0:
            cout << "退出系统。\n";
            return 0;
        }
    }
}