#ifndef DOCUMENT_BUILDER_HPP
#define DOCUMENT_BUILDER_HPP

#include "document.hpp"
#include <string>
#include <vector>

// Вспомогательный класс
// Отвечает за разбиение текста на слова и нормализацию
class DocumentBuilder
{
  public:
    // Создает документ из имени и текста
    // doc_id: уникальный идентификатор документа
    // name: имя документа
    // content: текстовое содержимое
    static Document create(Document::DocumentId doc_id, const std::string& name, const std::string& content);

    // Разбитвает текст на слова
    // Удаляет пунктуацию и преобразует в нижний регистр
    static std::vector<std::string> tokenize(const std::string& text);

    // Приводит слово к нижнему регистру
    static std::string normalize_word(const std::string& word);

  private:
    // Проверяет является ли символ словесным
    static bool is_word_char(char c);

    // Удаляет символы пунктуации из слова
    static std::string remove_punctuation(const std::string& word);
};

#endif // DOCUMENT_BUILDER_HPP
