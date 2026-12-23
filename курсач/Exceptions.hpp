#ifndef COST_CALC_EXCEPTIONS_HPP
#define COST_CALC_EXCEPTIONS_HPP

#include <exception>
#include <string>

namespace cost_calc {

    class CostSystemException : public std::exception {
    protected:
        std::string message_;
    public:
        explicit CostSystemException(const std::string& msg) : message_(msg) {}
        const char* what() const noexcept override { return message_.c_str(); }
    };

    class AuthException : public CostSystemException {
    public:
        explicit AuthException(const std::string& msg)
            : CostSystemException("Ошибка авторизации: " + msg) {
        }
    };

    class ValidationException : public CostSystemException {
    public:
        explicit ValidationException(const std::string& msg)
            : CostSystemException("Ошибка валидации данных: " + msg) {
        }
    };

    class FileStorageException : public CostSystemException {
    public:
        explicit FileStorageException(const std::string& msg)
            : CostSystemException("Ошибка файловой операции: " + msg) {
        }
    };

} // namespace cost_calc

#endif