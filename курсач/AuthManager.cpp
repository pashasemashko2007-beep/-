#include "AuthManager.hpp"
#include "Exceptions.hpp"
#include "Utils.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace cost_calc {

    AuthManager::AuthManager(const std::string& usersFilePath)
        : usersFilePath_(usersFilePath), hasCurrentUser_(false), currentUser_{ "", "", UserRole::VIEWER } {
        const fs::path p(usersFilePath_);
        if (p.has_parent_path()) {
            std::error_code ec;
            fs::create_directories(p.parent_path(), ec);
        }
        loadFromFile();
        if (users_.empty()) {
            ensureDefaultUsers();
            saveToFile();
        }
    }

    void AuthManager::ensureDefaultUsers() {
        users_ = {
            { "admin", security::encryptPassword("admin123"), UserRole::ADMIN },
            { "calc", security::encryptPassword("calc123"), UserRole::CALCULATOR },
            { "viewer", security::encryptPassword("view123"), UserRole::VIEWER }
        };
    }

    void AuthManager::loadFromFile() {
        users_.clear();
        std::ifstream ifs(usersFilePath_);
        if (!ifs.is_open()) return;
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::string uname, phash;
            int roleInt = 1;
            if (iss >> uname >> phash >> roleInt) {
                UserRole r = UserRole::VIEWER;
                if (roleInt == 2) r = UserRole::CALCULATOR;
                else if (roleInt == 3) r = UserRole::ADMIN;
                users_.push_back({ uname, phash, r });
            }
        }
        if (ifs.bad()) throw FileStorageException("Сбой чтения файла пользователей: " + usersFilePath_);
    }

    void AuthManager::saveToFile() const {
        const fs::path p(usersFilePath_);
        if (p.has_parent_path()) {
            std::error_code ec;
            fs::create_directories(p.parent_path(), ec);
        }
        std::ofstream ofs(usersFilePath_, std::ios::trunc);
        if (!ofs.is_open()) throw FileStorageException("Не удалось открыть файл пользователей: " + usersFilePath_);
        for (const auto& u : users_) {
            ofs << u.username << " " << u.passwordHash << " " << static_cast<int>(u.role) << "\n";
            if (ofs.fail()) throw FileStorageException("Ошибка записи в файл пользователей: " + usersFilePath_);
        }
    }

    bool AuthManager::login(const std::string& username, const std::string& plainPassword) {
        const std::string candidateHash = security::encryptPassword(plainPassword);
        for (const auto& u : users_) {
            if (u.username == username && u.passwordHash == candidateHash) {
                currentUser_ = u;
                hasCurrentUser_ = true;
                return true;
            }
        }
        hasCurrentUser_ = false;
        return false;
    }

    void AuthManager::logout() noexcept {
        hasCurrentUser_ = false;
        currentUser_.username.clear();
        currentUser_.passwordHash.clear();
        currentUser_.role = UserRole::VIEWER;
    }

    bool AuthManager::registerUser(const std::string& username, const std::string& plainPassword, UserRole role) {
        if (username.empty() || plainPassword.size() < 4) {
            throw ValidationException("Логин не должен быть пустым, пароль — не менее 4 символов.");
        }
        for (const auto& u : users_) {
            if (u.username == username) throw ValidationException("Пользователь с таким логином уже существует.");
        }
        users_.push_back({ username, security::encryptPassword(plainPassword), role });
        saveToFile();
        return true;
    }

    std::string AuthManager::roleToString(UserRole role) {
        switch (role) {
        case UserRole::ADMIN: return "Администратор";
        case UserRole::CALCULATOR: return "Экономист-калькулятор";
        case UserRole::VIEWER:
        default: return "Наблюдатель";
        }
    }

} // namespace cost_calc