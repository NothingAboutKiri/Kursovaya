#include "words.hpp"

#include <fstream>
#include <iterator>

#include "credentials.hpp"
#include "util/vector.h"

using namespace std;


static string Lower(string text) {
    string upper = "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ";
    string lower = "абвгдеёжзийклмнопрстуфхцчшщъыьэюя";
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] += 'a' - 'A';
        } else if (text[i] < 0 && i + 1 < text.size()) {
            for (size_t j = 0; j < upper.size(); j += 2) {
                if (text.compare(i, 2, upper, j, 2) == 0) {
                    text.replace(i, 2, lower, j, 2);
                    ++i;
                    break;
                }
            }
        }
    }
    return text;
}

static string Trim(const string& text) {
    size_t begin = text.find_first_not_of(" \t");
    if (begin == string::npos)
        return "";
    size_t end = text.find_last_not_of(" \t");
    return text.substr(begin, end - begin + 1);
}

static string ReadFile(const string& path) {
    if (path.empty())
        return "";
    ifstream input(path, ios::binary);
    if (!input)
        return "";
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
}

static Vector<string> ReadWords() {
    string words = Environment("MOD_WORDS");
    if (words.empty()) {
        string path = Environment("MOD_WORDS_FILE");
        if (path.empty())
            path = "profanity.txt";
        words = ReadFile(path);
    }

    Vector<string> result;
    string word;
    for (char c : words) {
        if (c == ',' || c == '\n' || c == '\r') {
            string clean = Trim(word);
            if (!clean.empty())
                result.PushBack(Lower(clean));
            word.clear();
        } else {
            word += c;
        }
    }
    string clean = Trim(word);
    if (!clean.empty())
        result.PushBack(Lower(clean));
    return result;
}

size_t RemoveBlockedWords(string& text) {
    Vector<string> words = ReadWords();
    string folded = Lower(text);
    size_t removed = 0;
    for (size_t i = 0; i < words.Size(); ++i) {
        const string& word = words[i];
        size_t pos = folded.find(word);
        while (pos != string::npos) {
            text.erase(pos, word.size());
            folded.erase(pos, word.size());
            ++removed;
            pos = folded.find(word);
        }
    }
    return removed;
}

bool ContainsBlockedWords(const string& text) {
    Vector<string> words = ReadWords();
    string folded = Lower(text);
    for (size_t i = 0; i < words.Size(); ++i) {
        if (folded.find(words[i]) != string::npos)
            return true;
    }
    return false;
}

