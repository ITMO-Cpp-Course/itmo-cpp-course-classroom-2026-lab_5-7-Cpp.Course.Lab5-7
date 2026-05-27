#ifndef RESULT_HPP
#define RESULT_HPP

#include <expected>
#include <optional>

enum class ErrorCode
{
    // Успешное завершение
    SUCCESS = 0,

    // Ошибки Document
    INVALID_DOCUMENT_ID = 1,
    EMPTY_DOCUMENT_NAME = 2,

    // Ошибки DocumentBuilder
    EMPTY_TEXT = 3,

    // Ошибки InvertedIndex
    WORD_NOT_FOUND = 4,

    // Ошибки IndexStore
    DOCUMENT_NOT_FOUND = 5,
    EMPTY_SEARCH_WORD = 6,

    // Ошибки UpdateTransaction
    TRANSACTION_NOT_ACTIVE = 7,
    INVALID_INDEX_STORE = 8,
    TRANSACTION_ALREADY_COMMITTED = 9,
};

template <typename T> class Result : public std::expected<T, ErrorCode>
{
  public:
    Result() = default;

    Result(ErrorCode code) : std::expected<T, ErrorCode>(std::unexpected<ErrorCode>(code)) {}

    Result(const T& r) : std::expected<T, ErrorCode>(r) {}

    bool is_error() const
    {
        return !this->has_value();
    }

    ErrorCode error_code() const
    {
        return this->error();
    }
};

template <> class Result<void> : public std::expected<void, ErrorCode>
{
  public:
    Result() = default;

    Result(ErrorCode code) : std::expected<void, ErrorCode>(std::unexpected<ErrorCode>(code)) {}

    bool is_error() const
    {
        return !has_value();
    }

    ErrorCode error_code() const
    {
        return error();
    }
};

#endif // RESULT_HPP