#ifndef UPDATE_TRANSACTION_HPP
#define UPDATE_TRANSACTION_HPP

#include "document.hpp"
#include "result.hpp"
#include <string>
#include <vector>

// Предварительное объявление
class IndexStore;

// RAII-объект для безопасного выполнения транзакций обновления индекса

class UpdateTransaction
{
  public:
    // Конструктор (обычно вызывается через IndexStore::begin_transaction())
    explicit UpdateTransaction(IndexStore& store);

    // Запрещает копирование (объект может быть только один)
    UpdateTransaction(const UpdateTransaction&) = delete;
    UpdateTransaction& operator=(const UpdateTransaction&) = delete;

    // Разрешает перемещение
    UpdateTransaction(UpdateTransaction&& other) noexcept;
    UpdateTransaction& operator=(UpdateTransaction&& other) noexcept;

    // Деструктор - автоматически откатывает изменения, если commit() не был вызван
    ~UpdateTransaction();

    // Добавить документ в транзакцию
    // Изменения не применяются к основному индексу до вызова commit()
    Result<void> add_document(const Document& doc);

    // Удаляет документ в транзакции
    Result<void> remove_document(Document::DocumentId doc_id);

    // Выполняет поиск (работает с текущим состоянием транзакции)
    Result<std::vector<DocumentPtr>> search(const std::string& word) const;

    // фиксируеи транзакцию - применить все изменения к основному индексу
    // После успешного commit(), деструктор не откатит изменения
    Result<void> commit();

    // Явно откатывает транзакцию
    // После вызова этого метода транзакция считается завершённой
    void rollback();

    // Проверяет, активна ли транзакция
    bool is_active() const;

  private:
    IndexStore* store_; // Указатель на основной индекс
    bool committed_;    // Флаг, был ли вызван commit()
    bool active_;       // Флаг активности транзакции
};

#endif // UPDATE_TRANSACTION_HPP
