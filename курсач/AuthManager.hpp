#ifndef COST_CALC_AUTH_MANAGER_HPP
#define COST_CALC_AUTH_MANAGER_HPP

#include <string>
#include <vector>

namespace cost_calc {

    enum class UserRole {
        VIEWER = 1,
        CALCULATOR = 2,
        ADMIN = 3
    };

    struct UserAccount {
        std::string username;
        std::string passwordHash;
        UserRole role = UserRole::VIEWER;
    };

    class AuthManager {
    private:
        std::string usersFilePath_;
        std::vector<UserAccount> users_;
        bool hasCurrentUser_;
        UserAccount currentUser_;

        void ensureDefaultUsers();
        void loadFromFile();
        void saveToFile() const;
    public:
        explicit AuthManager(const std::string& usersFilePath);

        bool login(const std::string& username, const std::string& plainPassword);
        void logout() noexcept;
        bool registerUser(const std::string& username, const std::string& plainPassword, UserRole role);

        bool isAuthenticated() const noexcept { return hasCurrentUser_; }
        std::string getCurrentUsername() const { return hasCurrentUser_ ? currentUser_.username : std::string("Гость"); }
        UserRole getCurrentRole() const noexcept { return hasCurrentUser_ ? currentUser_.role : UserRole::VIEWER; }

        static std::string roleToString(UserRole role);
    };

} // namespace cost_calc

#endif