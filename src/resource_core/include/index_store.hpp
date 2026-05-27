#ifndef INDEX_STORE_HPP
#define INDEX_STORE_HPP

#include "inverted_index.hpp"
#include "result.hpp"
#include <memory>
#include <string>

// Предварительное объявление
class UpdateTransaction;

// Менеджер для управления индексом и документами с поддержкой транзакций
// Все операции возвращают Result для явной обработки ошибок
class IndexStore
{
  public:
    IndexStore();

    // Добавляет документ в индекс
    // Если документ с таким ID уже существует, будет заменён
    Result<void> add_document(const Document& doc);

    // Удаляет документ из индекса
    // Возвращает ошибку, если документ не существует
    Result<void> remove_document(Document::DocumentId doc_id);

    // Нахолит все документы, содержащие заданное слово
    Result<std::vector<DocumentPtr>> search(const std::string& word) const;

    // Получает количество вхождений слова в каждом документе
    Result<InvertedIndex::WordOccurrences> get_occurrences(const std::string& word) const;

    // Получает документ по ID
    Result<DocumentPtr> get_document(Document::DocumentId doc_id) const;

    // Получает количество документов в индексе
    size_t document_count() const;

    // Получает количество уникальных слов в индексе
    size_t word_count() const;

    // Начать транзакцию обновления
    // Возвращает объект транзакции для выполнения изменений
    UpdateTransaction begin_transaction();

  private:
    // Основной индекс
    std::unique_ptr<InvertedIndex> index_;

    // Поддерживает копию индекса для отката при ошибке транзакции
    std::unique_ptr<InvertedIndex> index_backup_;
    friend class UpdateTransaction; // иначе не видел методы

    // Внутренний метод для начала резервной копии
    void create_backup();

    // Внутренний метод для отката к резервной копии
    void restore_from_backup();
};

#endif // INDEX_STORE_HPP
