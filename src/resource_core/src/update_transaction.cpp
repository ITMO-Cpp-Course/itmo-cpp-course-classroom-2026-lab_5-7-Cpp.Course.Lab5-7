#include "update_transaction.hpp"
#include "index_store.hpp"

UpdateTransaction::UpdateTransaction(IndexStore& store) : store_(&store), committed_(false), active_(true) {}

UpdateTransaction::UpdateTransaction(UpdateTransaction&& other) noexcept
    : store_(other.store_), committed_(other.committed_), active_(other.active_)
{
    // Перемещает владение - старый объект больше не активен
    other.active_ = false;
}

UpdateTransaction& UpdateTransaction::operator=(UpdateTransaction&& other) noexcept
{
    if (this != &other)
    {
        // Если текущая транзакция активна, откатить её
        if (active_ && !committed_)
        {
            rollback();
        }

        store_ = other.store_;
        committed_ = other.committed_;
        active_ = other.active_;

        // Перемещает владение
        other.active_ = false;
    }
    return *this;
}

UpdateTransaction::~UpdateTransaction()
{
    // Если транзакция активна и не была зафиксирована, откатить её
    if (active_ && !committed_ && store_)
    {
        rollback();
    }
}

Result<void> UpdateTransaction::add_document(const Document& doc)
{
    if (!active_)
    {
        return Result<void>(ErrorCode::TRANSACTION_NOT_ACTIVE);
    }

    if (!store_)
    {
        return Result<void>(ErrorCode::INVALID_INDEX_STORE);
    }

    // ПЫтаемся  добавить документ в основной индекс
    // Если это не удалось, при откате будет восстановлена старая версия
    return store_->add_document(doc);
}

Result<void> UpdateTransaction::remove_document(Document::DocumentId doc_id)
{
    if (!active_)
    {
        return Result<void>(ErrorCode::TRANSACTION_NOT_ACTIVE);
    }

    if (!store_)
    {
        return Result<void>(ErrorCode::INVALID_INDEX_STORE);
    }

    return store_->remove_document(doc_id);
}

Result<std::vector<DocumentPtr>> UpdateTransaction::search(const std::string& word) const
{
    if (!active_)
    {
        return Result<std::vector<DocumentPtr>>(ErrorCode::TRANSACTION_NOT_ACTIVE);
    }

    if (!store_)
    {
        return Result<std::vector<DocumentPtr>>(ErrorCode::INVALID_INDEX_STORE);
    }

    return store_->search(word);
}

Result<void> UpdateTransaction::commit()
{
    if (!active_)
    {
        return Result<void>(ErrorCode::TRANSACTION_NOT_ACTIVE);
    }

    if (!store_)
    {
        return Result<void>(ErrorCode::INVALID_INDEX_STORE);
    }

    // Фиксируем изменения
    committed_ = true;
    active_ = false;

    return Result<void>();
}

void UpdateTransaction::rollback()
{
    if (!active_ || !store_)
    {
        return;
    }

    // Откатывает изменения
    store_->restore_from_backup();

    committed_ = false;
    active_ = false;
}

bool UpdateTransaction::is_active() const
{
    return active_;
}
