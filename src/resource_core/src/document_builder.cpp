#include "document_builder.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

Document DocumentBuilder::create(Document::DocumentId doc_id, const std::string& name, const std::string& content)
{
    return Document(doc_id, name, content);
}

std::vector<std::string> DocumentBuilder::tokenize(const std::string& text)
{
    std::vector<std::string> tokens;
    std::string current_word;

    for (char c : text)
    {
        if (is_word_char(c))
        {
            // Добавляет символ в текущее слово
            current_word += c;
        }
        else
        {
            // Если появилось слово, обработать и добавить его
            if (!current_word.empty())
            {
                std::string normalized = normalize_word(current_word);
                if (!normalized.empty())
                {
                    tokens.push_back(normalized);
                }
                current_word.clear();
            }
        }
    }

    // Обрабатывает последнее слово
    if (!current_word.empty())
    {
        std::string normalized = normalize_word(current_word);
        if (!normalized.empty())
        {
            tokens.push_back(normalized);
        }
    }

    return tokens;
}

std::string DocumentBuilder::normalize_word(const std::string& word)
{
    std::string normalized = remove_punctuation(word);

    // Преобразовывает в нижний регистр
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](char c) { return std::tolower(c); });

    return normalized;
}

bool DocumentBuilder::is_word_char(char c)
{
    // цифра или подчёркивание считаются частью слова
    return std::isalnum(c) || c == '_';
}

std::string DocumentBuilder::remove_punctuation(const std::string& word)
{
    std::string result;
    for (char c : word)
    {
        // Сохраняет буквы, цифры и подчёркивание
        if (std::isalnum(c) || c == '_')
        {
            result += c;
        }
    }
    return result;
}
