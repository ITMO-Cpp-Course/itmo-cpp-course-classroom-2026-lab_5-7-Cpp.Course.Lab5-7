#include "lab5/resource/update_transaction.hpp"
#include "lab5/resource/index_store.hpp"

namespace lab5::resource
{

UpdateTransaction::UpdateTransaction(IndexStore& store) : store_(&store), active_(true), committed_(false) {}

UpdateTransaction::~UpdateTransaction()
{
    if (active_ && !committed_ && store_)
    {
        store_->RollbackChanges();
    }
}

UpdateTransaction::UpdateTransaction(UpdateTransaction&& other) noexcept
    : store_(other.store_), active_(other.active_), committed_(other.committed_)
{
    other.store_ = nullptr;
    other.active_ = false;
    other.committed_ = false;
}

UpdateTransaction& UpdateTransaction::operator=(UpdateTransaction&& other) noexcept
{
    if (this != &other)
    {
        if (active_ && !committed_ && store_)
        {
            store_->RollbackChanges();
        }
        store_ = other.store_;
        active_ = other.active_;
        committed_ = other.committed_;
        other.store_ = nullptr;
        other.active_ = false;
        other.committed_ = false;
    }
    return *this;
}

Result<void> UpdateTransaction::AddDocument(const Document& doc)
{
    if (!active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }
    if (committed_)
    {
        return std::unexpected(ErrorCode::TransactionAlreadyCommitted);
    }

    if (doc.GetId() <= 0)
    {
        return std::unexpected(ErrorCode::InvalidDocumentId);
    }
    if (doc.GetText().empty())
    {
        return std::unexpected(ErrorCode::EmptyDocumentText);
    }

    // Проверка на дубликат ID
    const Document* existing = store_->index_.GetDocument(doc.GetId());
    if (existing != nullptr)
    {
        return std::unexpected(ErrorCode::DuplicateDocumentId);
    }

    // Сохраняем операцию для коммита
    store_->pending_operations_.push_back({IndexStore::PendingOperation::Type::Add, doc.GetId(), doc});

    return {};
}

Result<void> UpdateTransaction::RemoveDocument(int docId)
{
    if (!active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }
    if (committed_)
    {
        return std::unexpected(ErrorCode::TransactionAlreadyCommitted);
    }

    if (docId <= 0)
    {
        return std::unexpected(ErrorCode::InvalidDocumentId);
    }

    const Document* doc = store_->index_.GetDocument(docId);
    if (!doc)
    {
        return {};
    }

    store_->pending_operations_.push_back(
        {IndexStore::PendingOperation::Type::Remove, docId, std::make_optional(*doc)});

    return {};
}

Result<void> UpdateTransaction::Commit()
{
    if (!active_)
    {
        return std::unexpected(ErrorCode::TransactionNotActive);
    }
    if (committed_)
    {
        return std::unexpected(ErrorCode::TransactionAlreadyCommitted);
    }

    // Применяем все изменения
    for (const auto& op : store_->pending_operations_)
    {
        switch (op.type)
        {
        case IndexStore::PendingOperation::Type::Add:
            if (op.document.has_value())
            {
                Document doc_copy = op.document.value();
                store_->index_.AddDocument(std::move(doc_copy));
            }
            break;
        case IndexStore::PendingOperation::Type::Remove:
            store_->index_.RemoveDocument(op.docId);
            break;
        }
    }

    store_->pending_operations_.clear();
    store_->transaction_active_ = false;

    active_ = false;
    committed_ = true;

    return {};
}

} // namespace lab5::resource