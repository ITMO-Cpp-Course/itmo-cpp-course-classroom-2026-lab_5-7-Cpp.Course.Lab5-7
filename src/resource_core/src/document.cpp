#include "document.hpp"

Document::Document(DocumentId doc_id, std::string name, std::string content)
    : doc_id_(doc_id), name_(std::move(name)), content_(std::move(content))
{
}

Document::DocumentId Document::id() const
{
    return doc_id_;
}

const std::string& Document::name() const
{
    return name_;
}

const std::string& Document::content() const
{
    return content_;
}

bool Document::operator==(const Document& other) const
{
    return doc_id_ == other.doc_id_;
}

bool Document::operator!=(const Document& other) const
{
    return !(*this == other);
}
