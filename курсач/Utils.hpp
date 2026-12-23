#ifndef COST_CALC_UTILS_HPP
#define COST_CALC_UTILS_HPP

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace cost_calc {

    inline double round2(double value) {
        return std::round(value * 100.0) / 100.0;
    }

    template <typename T>
    inline bool readNumberSafe(std::istream& in, T& outValue, T minVal, T maxVal) {
        if (!(in >> outValue)) {
            if (in.bad()) return false;
            in.clear();
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return false;
        }
        in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return outValue >= minVal && outValue <= maxVal;
    }

    inline std::string readLineNonEmpty(std::istream& in, const std::string& prompt) {
        std::string line;
        while (true) {
            std::cout << prompt;
            if (!std::getline(in, line)) {
                if (in.eof()) return "";
                in.clear();
                continue;
            }
            const size_t start = line.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) {
                std::cout << "Поле не может быть пустым. Повторите ввод.\n";
                continue;
            }
            const size_t end = line.find_last_not_of(" \t\r\n");
            return line.substr(start, end - start + 1);
        }
    }

    namespace security {

        inline std::string encryptPassword(const std::string& plainPassword, const std::string& salt = "BSUIR_COST_2026") {
            unsigned long long hash = 14695981039346656037ULL;
            const unsigned long long prime = 1099511628211ULL;
            const std::string salted = salt + ":" + plainPassword + ":" + std::to_string(plainPassword.size());
            for (unsigned char ch : salted) {
                hash ^= static_cast<unsigned long long>(ch);
                hash *= prime;
                hash ^= (hash >> 29);
            }
            std::ostringstream oss;
            oss << std::hex << std::setfill('0') << std::setw(16) << hash;
            return oss.str();
        }

    } // namespace security
} // namespace cost_calc

#endif