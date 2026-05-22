#include "lab5/resource/index_store.hpp"
#include "lab5/resource/update_transaction.hpp"

namespace lab5::resource
{

Result<void> IndexStore::ValidateDocument(const Document& doc) const
{
    if (doc.GetId() <= 0)
    {
        return std::unexpected(ErrorCode::InvalidDocumentId);
    }

    if (transaction_active_)
    {
        for (const auto& op : pending_operations_)
        {
            if (op.type == PendingOperation::Type::Add && op.docId == doc.GetId())
            {
                return std::unexpected(ErrorCode::DuplicateDocumentId);
            }
        }
    }

    return {};
}

Result<void> IndexStore::AddDocument(const Document& doc)
{
    if (transaction_active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }

    auto validation = ValidateDocument(doc);
    if (!validation)
    {
        return std::unexpected(validation.error());
    }

    if (doc.GetText().empty())
    {
        return std::unexpected(ErrorCode::EmptyDocumentText);
    }

    Document doc_copy = doc;
    index_.AddDocument(std::move(doc_copy));
    return {};
}

Result<void> IndexStore::RemoveDocument(int docId)
{
    if (transaction_active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }

    if (docId <= 0)
    {
        return std::unexpected(ErrorCode::InvalidDocumentId);
    }

    index_.RemoveDocument(docId);
    return {};
}

Result<std::vector<int>> IndexStore::SearchWord(const std::string& word) const
{
    if (word.empty())
    {
        return std::unexpected(ErrorCode::InvalidWord);
    }

    return index_.SearchWord(word);
}

Result<int> IndexStore::GetWordCount(const std::string& word, int docId) const
{
    if (word.empty())
    {
        return std::unexpected(ErrorCode::InvalidWord);
    }

    if (docId <= 0)
    {
        return std::unexpected(ErrorCode::InvalidDocumentId);
    }

    return index_.GetWordCountInDocument(word, docId);
}

Result<std::unique_ptr<UpdateTransaction>> IndexStore::BeginTransaction()
{
    if (transaction_active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }

    transaction_active_ = true;
    pending_operations_.clear();

    return std::make_unique<UpdateTransaction>(*this);
}
void IndexStore::RollbackChanges()
{
    pending_operations_.clear();
    transaction_active_ = false;
}

} // namespace lab5::resource