#ifndef COST_CALC_SYSTEM_APP_HPP
#define COST_CALC_SYSTEM_APP_HPP

#include "AuthManager.hpp"
#include "Entities.hpp"
#include "PricingStrategy.hpp"
#include "Repository.hpp"
#include <fstream>
#include <memory>
#include <string>

namespace cost_calc {

    class SystemLogger {
    private:
        std::ofstream logStream_;
        static int s_entryCount;
        explicit SystemLogger(const std::string& logPath);
    public:
        static SystemLogger& getInstance();
        SystemLogger(const SystemLogger&) = delete;
        SystemLogger& operator=(const SystemLogger&) = delete;
        ~SystemLogger();

        void log(const std::string& level, const std::string& message);
        static int getEntryCount() noexcept { return s_entryCount; }
    };

    class CostSystemApp {
    private:
        std::string dataDir_;
        std::string textDbPath_;
        std::string binaryDbPath_;
        std::string reportPath_;

        AuthManager authManager_;
        Repository<std::shared_ptr<BatchCostRecord>> catalog_;
        std::unique_ptr<IPricingStrategy> pricingStrategy_;

        void initDirectoriesAndSeedData();
        void loadFromTextFile();
        void saveToTextFile() const;
        void saveToBinaryFile() const;
        void loadFromBinaryFile();

        double calcMarginByValue(double unitCost, double price) const;
        void applyOverheadAdjustmentByRef(BatchCostRecord& record, double deltaPercent) const;

        void handleLoginMenu();
        void showMainMenu();
        void viewAllRecords() const;
        void addRecord();
        void editRecord();
        void deleteRecord();
        void searchRecords() const;
        void filterRecords() const;
        void sortRecords();
        void runPricingSimulation();
        void generateAndSaveReport() const;
        void manageUsers();
        bool requireRole(UserRole minRole) const;
    public:
        explicit CostSystemApp(const std::string& dataDir = "data");
        void run();
    };

} // namespace cost_calc

#endif