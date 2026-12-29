#pragma once
#include "../include/map.hpp"
#include <cstring>
struct Word
{
    char text[64] = {};
};
struct Meaning
{
    char text[256] = {};
};
struct WordLess
{
    bool operator()(const Word &a, const Word &b) const
    {
        return std::strcmp(a.text, b.text) < 0;
    }
};
class Dictionary
{
private:
    gyx::map<Word, Meaning, WordLess> words;

public:
    bool addWord(const Word &word, const Meaning &meaning);
    bool deleteWord(const Word &word);
    bool searchWord(const Word &word, Meaning &meaning) const;
    bool updateWord(const Word &word, const Meaning &meaning);
    void showWords() const;
    std::size_t getSize() const;
    bool loadFile(const char *filename);
    bool saveFile(const char *filename) const;
    void mergeDictionary(Dictionary &other);
};