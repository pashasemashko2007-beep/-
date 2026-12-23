#ifndef COST_CALC_REPOSITORY_HPP
#define COST_CALC_REPOSITORY_HPP

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace cost_calc {

    template <typename T>
    class Repository {
    private:
        std::vector<T> items_;
    public:
        void add(const T& item) { items_.push_back(item); }

        bool removeById(int id) {
            const auto it = std::remove_if(items_.begin(), items_.end(),
                [id](const T& elem) { return elem && elem->getId() == id; });
            if (it == items_.end()) return false;
            items_.erase(it, items_.end());
            return true;
        }

        T* findById(int id) {
            for (auto& elem : items_) {
                if (elem && elem->getId() == id) return &elem;
            }
            return nullptr;
        }

        const T* findById(int id) const {
            for (const auto& elem : items_) {
                if (elem && elem->getId() == id) return &elem;
            }
            return nullptr;
        }

        template <typename Predicate>
        std::vector<T> filter(Predicate pred) const {
            std::vector<T> result;
            for (const auto& elem : items_) {
                if (pred(elem)) result.push_back(elem);
            }
            return result;
        }

        template <typename Compare>
        void sortBy(Compare comp) { std::sort(items_.begin(), items_.end(), comp); }

        const std::vector<T>& getAll() const noexcept { return items_; }
        size_t size() const noexcept { return items_.size(); }
        bool empty() const noexcept { return items_.empty(); }
        void clear() noexcept { items_.clear(); }
    };

    template <typename NumType>
    std::string formatCurrency(NumType val, const std::string& suffix = " руб.") {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << val << suffix;
        return oss.str();
    }

} // namespace cost_calc

#endif