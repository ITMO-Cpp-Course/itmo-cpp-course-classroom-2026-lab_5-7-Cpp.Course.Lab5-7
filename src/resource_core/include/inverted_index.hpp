#ifndef INVERTED_INDEX_HPP
#define INVERTED_INDEX_HPP

#include "document.hpp"
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Инвертированный индекс для быстрого поиска документов по словам
// Структура данных, которая по слову быстро возвращает список документов, в которых оно встречается
class InvertedIndex
{
  public:
    // Тип для хранения количества вхождений слова в документ
    using WordOccurrences = std::unordered_map<Document::DocumentId, unsigned int>;

    InvertedIndex();

    InvertedIndex(const InvertedIndex& other) = default;

    InvertedIndex& operator=(const InvertedIndex& other) = default;

    // Добавить документ в индекс
    // words: список слов из документа
    // doc: сам документ
    void add_document(const std::vector<std::string>& words, DocumentPtr doc);

    // Удаляет документ из индекса
    // doc_id: ID документа для удаления
    void remove_document(Document::DocumentId doc_id);

    // Находит все документы, содержащие заданное слово
    // word: слово для поиска
    // Возвращает вектор документов, содержащих это слово
    std::vector<DocumentPtr> search(const std::string& word) const;

    // Получает количество вхождений слова в каждом документе
    // word: слово для поиска
    // Возвращает информацию о вхождениях: (doc_id -> количество)
    const WordOccurrences& get_occurrences(const std::string& word) const;

    // Проверяет, содержит ли индекс слово
    bool contains_word(const std::string& word) const;

    // Получает общее количество уникальных слов в индексе
    size_t word_count() const;

    // Получает  общее количество документов в индексе
    size_t document_count() const;

    // Получает список всех слов в индексе
    std::vector<std::string> get_all_words() const;

    // Получает документ по ID
    DocumentPtr get_document(Document::DocumentId doc_id) const;

  private:
    // Основная структура индекса: слово -> (doc_id -> количество вхождений)
    std::map<std::string, WordOccurrences> index_;

    // Хранилище документов для быстрого доступа
    std::unordered_map<Document::DocumentId, DocumentPtr> documents_;

    // Пустое хранилище для возврата при поиске несуществующего слова
    static const WordOccurrences empty_occurrences_;
};

#endif // INVERTED_INDEX_HPP