#ifndef RESULT_HPP
#define RESULT_HPP

#include <optional>
#include <variant>

enum class ErrorCode
{
    SUCCESS = 0,
    INVALID_DOCUMENT_ID = 1,
    EMPTY_DOCUMENT_NAME = 2,
    EMPTY_TEXT = 3,
    WORD_NOT_FOUND = 4,
    DOCUMENT_NOT_FOUND = 5,
    EMPTY_SEARCH_WORD = 6,
    TRANSACTION_NOT_ACTIVE = 7,
    INVALID_INDEX_STORE = 8,
    TRANSACTION_ALREADY_COMMITTED = 9,
};

template <typename T> class Result
{
  private:
    std::variant<T, ErrorCode> data_;

  public:
    Result() = delete;

    Result(const T& value) : data_(value) {}

    Result(ErrorCode code) : data_(code) {}

    bool has_value() const
    {
        return std::holds_alternative<T>(data_);
    }

    bool is_error() const
    {
        return !has_value();
    }

    T& value()
    {
        return std::get<T>(data_);
    }

    const T& value() const
    {
        return std::get<T>(data_);
    }

    ErrorCode error() const
    {
        return std::get<ErrorCode>(data_);
    }

    ErrorCode error_code() const
    {
        return error();
    }
};

template <> class Result<void>
{
  private:
    bool has_val_;
    ErrorCode error_;

  public:
    Result() : has_val_(true) {}

    Result(ErrorCode code) : has_val_(false), error_(code) {}

    bool has_value() const
    {
        return has_val_;
    }

    bool is_error() const
    {
        return !has_val_;
    }

    ErrorCode error() const
    {
        return error_;
    }

    ErrorCode error_code() const
    {
        return error_;
    }
};

#endif // RESULT_HPP