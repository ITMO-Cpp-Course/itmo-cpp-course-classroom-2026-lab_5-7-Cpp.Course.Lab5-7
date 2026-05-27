#include "inverted_index.hpp"
#include "document_builder.hpp"

// Инициализация статического члена класса
const InvertedIndex::WordOccurrences InvertedIndex::empty_occurrences_;

InvertedIndex::InvertedIndex() {}

void InvertedIndex::add_document(const std::vector<std::string>& words, DocumentPtr doc)
{
    // Если документ с таким ID уже существует, удаляю его старую версию
    if (documents_.count(doc->id()))
    {
        remove_document(doc->id());
    }

    // Добавление документа в хранилище
    documents_[doc->id()] = doc;

    // Добавляю слова в индекс
    for (const auto& word : words)
    {
        // Увеличивает счётчик вхождений этого слова в документ
        index_[word][doc->id()]++;
    }
}

void InvertedIndex::remove_document(Document::DocumentId doc_id)
{
    // Если документа нет в индексе, ничего не происходит
    if (!documents_.count(doc_id))
    {
        return;
    }

    // Удаляет из хранилища документов
    documents_.erase(doc_id);

    // Проходимся по всем словам в индексе
    for (auto it = index_.begin(); it != index_.end();)
    {
        // Удаление вхождения этого документа в слово
        it->second.erase(doc_id);

        // Если слово больше не встречается ни в одном документе, удаляем его
        if (it->second.empty())
        {
            it = index_.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

std::vector<DocumentPtr> InvertedIndex::search(const std::string& word) const
{
    std::vector<DocumentPtr> result;

    // Ищем слово в индексе
    auto it = index_.find(word);
    if (it == index_.end())
    {
        return result; // Слово не найдено
    }

    // Для каждого документа, содержащего слово, добавить его в результат
    for (const auto& [doc_id, count] : it->second)
    {
        if (documents_.count(doc_id))
        {
            result.push_back(documents_.at(doc_id));
        }
    }

    return result;
}

const InvertedIndex::WordOccurrences& InvertedIndex::get_occurrences(const std::string& word) const
{
    auto it = index_.find(word);
    if (it == index_.end())
    {
        return empty_occurrences_;
    }
    return it->second;
}

bool InvertedIndex::contains_word(const std::string& word) const
{
    return index_.count(word) > 0;
}

size_t InvertedIndex::word_count() const
{
    return index_.size();
}

size_t InvertedIndex::document_count() const
{
    return documents_.size();
}

std::vector<std::string> InvertedIndex::get_all_words() const
{
    std::vector<std::string> words;
    for (const auto& [word, occurrences] : index_)
    {
        words.push_back(word);
    }
    return words;
}

DocumentPtr InvertedIndex::get_document(Document::DocumentId doc_id) const
{
    auto it = documents_.find(doc_id);
    if (it == documents_.end())
    {
        return nullptr;
    }
    return it->second;
}
