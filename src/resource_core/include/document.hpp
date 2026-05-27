#ifndef DOCUMENT_HPP
#define DOCUMENT_HPP

#include <memory>
#include <string>

// Представляет один текстовый документ
// Каждый документ имеет уникальный ID, имя и содержимое
class Document
{
  public:
    using DocumentId = unsigned int;

    // Конструктор документа
    // doc_id: уникальный идентификатор документа
    // name: имя документа
    // content: текстовое содержимое документа
    Document(DocumentId doc_id, std::string name, std::string content);

    // Получить ID документа
    DocumentId id() const;

    // Получить имя документа
    const std::string& name() const;

    // Получить содержимое документа
    const std::string& content() const;

    // Сравнение документов по ID
    bool operator==(const Document& other) const;
    bool operator!=(const Document& other) const;

  private:
    DocumentId doc_id_;
    std::string name_;
    std::string content_;
};

// Удобный typedef для общего использования
using DocumentPtr = std::shared_ptr<const Document>;

#endif // DOCUMENT_HPP
