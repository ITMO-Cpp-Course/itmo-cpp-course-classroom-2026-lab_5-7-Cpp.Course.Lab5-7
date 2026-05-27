#include "index_store.hpp"
#include "document_builder.hpp"
#include "update_transaction.hpp"
#include <algorithm>

IndexStore::IndexStore() : index_(std::make_unique<InvertedIndex>()), index_backup_(std::make_unique<InvertedIndex>())
{
}

Result<void> IndexStore::add_document(const Document& doc)
{
    // Проверяем, что документ имеет непустой ID
    if (doc.id() == 0)
    {
        return Result<void>(ErrorCode::INVALID_DOCUMENT_ID);
    }

    // Проверяем, что документ имеет имя
    if (doc.name().empty())
    {
        return Result<void>(ErrorCode::EMPTY_DOCUMENT_NAME);
    }

    // Разбиваем текст документа на слова
    auto words = DocumentBuilder::tokenize(doc.content());

    // Создем общий указатель на документ
    auto doc_ptr = std::make_shared<const Document>(doc);

    // Добавляем документ в индекс
    index_->add_document(words, doc_ptr);

    return Result<void>{};
}

Result<void> IndexStore::remove_document(Document::DocumentId doc_id)
{
    // Проверяем, что документ существует
    if (!index_->get_document(doc_id))
    {
        return Result<void>(ErrorCode::DOCUMENT_NOT_FOUND);
    }

    // Удаляем документ
    index_->remove_document(doc_id);

    return Result<void>();
}

Result<std::vector<DocumentPtr>> IndexStore::search(const std::string& word) const
{
    // Проверяем, что слово не пустое
    if (word.empty())
    {
        return Result<std::vector<DocumentPtr>>(ErrorCode::EMPTY_SEARCH_WORD);
    }

    // Выполняем поиск
    auto result = index_->search(word);

    return Result<std::vector<DocumentPtr>>(result);
}

Result<InvertedIndex::WordOccurrences> IndexStore::get_occurrences(const std::string& word) const
{
    if (word.empty())
    {
        return Result<InvertedIndex::WordOccurrences>(ErrorCode::EMPTY_SEARCH_WORD);
    }

    const auto& occurrences = index_->get_occurrences(word);
    return Result<InvertedIndex::WordOccurrences>(occurrences); // копия
}

Result<DocumentPtr> IndexStore::get_document(Document::DocumentId doc_id) const
{
    auto doc = index_->get_document(doc_id);
    if (!doc)
    {
        return Result<DocumentPtr>(ErrorCode::DOCUMENT_NOT_FOUND);
    }
    return Result<DocumentPtr>(doc);
}

size_t IndexStore::document_count() const
{
    return index_->document_count();
}

size_t IndexStore::word_count() const
{
    return index_->word_count();
}

UpdateTransaction IndexStore::begin_transaction()
{
    // Создаем резервную копию перед началом транзакции
    create_backup();
    return UpdateTransaction(*this);
}

void IndexStore::create_backup()
{
    // Создает новую резервную копию индекса
    index_backup_ = std::make_unique<InvertedIndex>(*index_);
}

void IndexStore::restore_from_backup()
{
    if (index_backup_)
    {
        index_ = std::move(index_backup_);
        // Создаю новый пустой бэкап для следующих транзакций
        index_backup_ = std::make_unique<InvertedIndex>();
    }
}