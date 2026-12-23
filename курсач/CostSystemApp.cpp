#include "CostSystemApp.hpp"
#include "Exceptions.hpp"
#include "Utils.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

namespace fs = std::filesystem;

namespace cost_calc {

    int SystemLogger::s_entryCount = 0;

    SystemLogger::SystemLogger(const std::string& logPath) {
        const fs::path p(logPath);
        if (p.has_parent_path()) fs::create_directories(p.parent_path());
        logStream_.open(logPath, std::ios::app);
    }

    SystemLogger& SystemLogger::getInstance() {
        static SystemLogger instance("data/system_audit.log");
        return instance;
    }

    SystemLogger::~SystemLogger() {
        if (logStream_.is_open()) {
            logStream_.flush();
            logStream_.close();
        }
    }

    void SystemLogger::log(const std::string& level, const std::string& message) {
        ++s_entryCount;
        if (!logStream_.is_open() || logStream_.bad()) return;
        const auto now = std::chrono::system_clock::now();
        const std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tmBuf{};
#if defined(_WIN32)
        localtime_s(&tmBuf, &t);
#else
        localtime_r(&t, &tmBuf);
#endif
        logStream_ << "[" << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S") << "] "
            << "[" << level << "] #" << s_entryCount << ": " << message << "\n";
        logStream_.flush();
    }

    CostSystemApp::CostSystemApp(const std::string& dataDir)
        : dataDir_(dataDir),
        textDbPath_(dataDir + "/products.txt"),
        binaryDbPath_(dataDir + "/products.bin"),
        reportPath_(dataDir + "/cost_report.txt"),
        authManager_(dataDir + "/users.txt"),
        pricingStrategy_(std::make_unique<StandardMarkupStrategy>()) {
        initDirectoriesAndSeedData();
    }

    void CostSystemApp::initDirectoriesAndSeedData() {
        fs::create_directories(dataDir_);
        if (fs::exists(textDbPath_)) {
            loadFromTextFile();
        }
        else {
            catalog_.add(ProductFactory::createBatchRecord(
                "MK-101", "Контроллер промышленный ПЛК-200", "Приборостроение",
                145.00, 62.50, 48.00, 0.25, 250, 0.02, "Базовая серия"));
            catalog_.add(ProductFactory::createBatchRecord(
                "EL-204", "Блок питания импульсный 24В/10А", "Электроника",
                38.40, 14.20, 12.60, 0.30, 600, 0.015, "Корпус из анодированного алюминия"));
            catalog_.add(ProductFactory::createBatchRecord(
                "ME-309", "Корпус шкафа распределительного IP65", "Металлообработка",
                92.00, 35.00, 29.50, 0.20, 150, 0.03, "Порошковая окраска"));
            saveToTextFile();
            saveToBinaryFile();
        }
    }

    void CostSystemApp::loadFromTextFile() {
        std::ifstream ifs(textDbPath_);
        if (!ifs.is_open()) throw FileStorageException("Не удалось открыть текстовую базу: " + textDbPath_);
        catalog_.clear();
        int maxId = 0;
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            int id = 0, vol = 100;
            double mat = 0.0, lab = 0.0, ovh = 0.0, markup = 0.2, defect = 0.0;
            std::string code, cat, name, notes;
            if (!(iss >> id >> code >> mat >> lab >> ovh >> markup >> vol >> defect)) {
                throw FileStorageException("Поврежден формат строки в файле: " + textDbPath_);
            }
            std::getline(iss >> std::ws, cat, '|');
            std::getline(iss, name, '|');
            std::getline(iss, notes);
            catalog_.add(std::make_shared<BatchCostRecord>(
                id, code, name, cat, mat, lab, ovh, markup, vol, defect, notes));
            if (id > maxId) maxId = id;
        }
        if (ifs.bad()) throw FileStorageException("Критическая ошибка чтения файла: " + textDbPath_);
        ProductItem::syncNextId(maxId);
    }

    void CostSystemApp::saveToTextFile() const {
        std::ofstream ofs(textDbPath_, std::ios::trunc);
        if (!ofs.is_open()) throw FileStorageException("Не удалось открыть текстовую базу: " + textDbPath_);
        for (const auto& item : catalog_.getAll()) {
            ofs << item->getId() << " " << item->getCode() << " "
                << std::fixed << std::setprecision(2)
                << item->getMaterialCost() << " " << item->getLaborCost() << " " << item->getOverheadCost() << " "
                << std::setprecision(4) << item->getMarkupRate() << " "
                << item->getBatchVolume() << " " << item->getDefectRate() << " "
                << item->getCategory() << "|" << item->getName() << "|" << item->getNotes() << "\n";
            if (ofs.fail()) throw FileStorageException("Ошибка записи в текстовую базу: " + textDbPath_);
        }
    }

    void CostSystemApp::saveToBinaryFile() const {
        std::ofstream bos(binaryDbPath_, std::ios::binary | std::ios::trunc);
        if (!bos.is_open()) throw FileStorageException("Не удалось открыть бинарный файл: " + binaryDbPath_);
        const size_t count = catalog_.size();
        bos.write(reinterpret_cast<const char*>(&count), sizeof(count));

        auto writeStr = [&bos](const std::string& s) {
            const size_t len = s.size();
            bos.write(reinterpret_cast<const char*>(&len), sizeof(len));
            if (len > 0) bos.write(s.data(), static_cast<std::streamsize>(len));
            };

        for (const auto& item : catalog_.getAll()) {
            const int id = item->getId();
            const double mat = item->getMaterialCost(), lab = item->getLaborCost(), ovh = item->getOverheadCost();
            const double markup = item->getMarkupRate(), defect = item->getDefectRate();
            const int vol = item->getBatchVolume();

            bos.write(reinterpret_cast<const char*>(&id), sizeof(id));
            writeStr(item->getCode());
            writeStr(item->getName());
            writeStr(item->getCategory());
            bos.write(reinterpret_cast<const char*>(&mat), sizeof(mat));
            bos.write(reinterpret_cast<const char*>(&lab), sizeof(lab));
            bos.write(reinterpret_cast<const char*>(&ovh), sizeof(ovh));
            bos.write(reinterpret_cast<const char*>(&markup), sizeof(markup));
            bos.write(reinterpret_cast<const char*>(&vol), sizeof(vol));
            bos.write(reinterpret_cast<const char*>(&defect), sizeof(defect));
            writeStr(item->getNotes());
            if (bos.fail()) throw FileStorageException("Ошибка записи в бинарный файл: " + binaryDbPath_);
        }
    }

    void CostSystemApp::loadFromBinaryFile() {
        std::ifstream bis(binaryDbPath_, std::ios::binary);
        if (!bis.is_open()) throw FileStorageException("Бинарный файл не найден: " + binaryDbPath_);
        size_t count = 0;
        bis.read(reinterpret_cast<char*>(&count), sizeof(count));
        if (bis.fail() || count > 1000000) throw FileStorageException("Ошибка чтения заголовка бинарного файла.");

        auto readStr = [&bis]() -> std::string {
            size_t len = 0;
            bis.read(reinterpret_cast<char*>(&len), sizeof(len));
            if (bis.fail() || len > 1000000) throw FileStorageException("Повреждена длина строки в бинарном файле.");
            std::string s(len, '\0');
            if (len > 0) bis.read(&s[0], static_cast<std::streamsize>(len));
            return s;
            };

        catalog_.clear();
        int maxId = 0;
        for (size_t i = 0; i < count; ++i) {
            int id = 0, vol = 100;
            double mat = 0.0, lab = 0.0, ovh = 0.0, markup = 0.2, defect = 0.0;
            bis.read(reinterpret_cast<char*>(&id), sizeof(id));
            const std::string code = readStr();
            const std::string name = readStr();
            const std::string cat = readStr();
            bis.read(reinterpret_cast<char*>(&mat), sizeof(mat));
            bis.read(reinterpret_cast<char*>(&lab), sizeof(lab));
            bis.read(reinterpret_cast<char*>(&ovh), sizeof(ovh));
            bis.read(reinterpret_cast<char*>(&markup), sizeof(markup));
            bis.read(reinterpret_cast<char*>(&vol), sizeof(vol));
            bis.read(reinterpret_cast<char*>(&defect), sizeof(defect));
            const std::string notes = readStr();
            if (bis.fail()) throw FileStorageException("Ошибка чтения записи из бинарного файла.");
            catalog_.add(std::make_shared<BatchCostRecord>(
                id, code, name, cat, mat, lab, ovh, markup, vol, defect, notes));
            if (id > maxId) maxId = id;
        }
        ProductItem::syncNextId(maxId);
    }

    double CostSystemApp::calcMarginByValue(double unitCost, double price) const {
        if (price <= 0.0) return 0.0;
        return round2(((price - unitCost) / price) * 100.0);
    }
    void CostSystemApp::applyOverheadAdjustmentByRef(BatchCostRecord& record, double deltaPercent) const {
        record.updateCosts(deltaPercent);
    }

    bool CostSystemApp::requireRole(UserRole minRole) const {
        if (!authManager_.isAuthenticated()) {
            std::cout << "Требуется авторизация.\n";
            return false;
        }
        if (static_cast<int>(authManager_.getCurrentRole()) < static_cast<int>(minRole)) {
            std::cout << "Недостаточно прав. Ваша роль: "
                << AuthManager::roleToString(authManager_.getCurrentRole()) << ".\n";
            return false;
        }
        return true;
    }

    void CostSystemApp::handleLoginMenu() {
        while (!authManager_.isAuthenticated()) {
            std::cout << "\n=== АВТОРИЗАЦИЯ ===\nДемо: admin/admin123, calc/calc123, viewer/view123\n";
            const std::string login = readLineNonEmpty(std::cin, "Логин: ");
            const std::string pass = readLineNonEmpty(std::cin, "Пароль: ");
            if (std::cin.eof()) throw CostSystemException("Завершение ввода (EOF).");
            if (authManager_.login(login, pass)) {
                SystemLogger::getInstance().log("INFO", "Вход пользователя: " + login);
                std::cout << "Успешный вход. Роль: " << AuthManager::roleToString(authManager_.getCurrentRole()) << "\n";
            }
            else {
                SystemLogger::getInstance().log("WARN", "Неудачная попытка входа: " + login);
                throw AuthException("неверный логин или пароль.");
            }
        }
    }

    void CostSystemApp::run() {
        while (true) {
            try {
                if (!authManager_.isAuthenticated()) handleLoginMenu();
                showMainMenu();
            }
            catch (const CostSystemException& ex) {
                std::cout << "\n[!] " << ex.what() << "\n";
                SystemLogger::getInstance().log("ERROR", ex.what());
                if (std::cin.eof()) break;
            }
            catch (const std::exception& ex) {
                std::cout << "\n[!] Системная ошибка: " << ex.what() << "\n";
                SystemLogger::getInstance().log("ERROR", ex.what());
                if (std::cin.eof()) break;
            }
        }
    }

    void CostSystemApp::showMainMenu() {
        while (authManager_.isAuthenticated()) {
            std::cout << "\n================ МЕНЮ ================\n"
                << "Пользователь: " << authManager_.getCurrentUsername()
                << " | Роль: " << AuthManager::roleToString(authManager_.getCurrentRole()) << "\n"
                << "1. Просмотр всех позиций\n2. Добавить позицию\n3. Редактировать позицию\n4. Удалить позицию\n"
                << "5. Поиск\n6. Фильтрация\n7. Сортировка\n8. Расчет заказа\n"
                << "9. Отчет (файл + экран)\n10. Бинарный файл (сохр./загр.)\n11. Пользователи (admin)\n0. Выход\nВыбор: ";
            int choice = -1;
            if (!readNumberSafe<int>(std::cin, choice, 0, 11)) {
                if (std::cin.eof()) { authManager_.logout(); return; }
                std::cout << "Некорректный ввод.\n";
                continue;
            }
            switch (choice) {
            case 1: viewAllRecords(); break;
            case 2: addRecord(); break;
            case 3: editRecord(); break;
            case 4: deleteRecord(); break;
            case 5: searchRecords(); break;
            case 6: filterRecords(); break;
            case 7: sortRecords(); break;
            case 8: runPricingSimulation(); break;
            case 9: generateAndSaveReport(); break;
            case 10: {
                if (!requireRole(UserRole::CALCULATOR)) break;
                std::cout << "1 - Сохранить, 2 - Загрузить: ";
                int sub = 0;
                if (readNumberSafe<int>(std::cin, sub, 1, 2)) {
                    if (sub == 1) { saveToBinaryFile(); std::cout << "Сохранено.\n"; }
                    else { loadFromBinaryFile(); saveToTextFile(); std::cout << "Загружено.\n"; }
                }
                break;
            }
            case 11: manageUsers(); break;
            case 0:
                SystemLogger::getInstance().log("INFO", "Выход: " + authManager_.getCurrentUsername());
                authManager_.logout();
                break;
            default: break;
            }
        }
    }

    void CostSystemApp::viewAllRecords() const {
        if (catalog_.empty()) { std::cout << "Список пуст.\n"; return; }
        for (const auto& item : catalog_.getAll()) {
            const CostComponent* basePtr = item.get();
            basePtr->printSummary(std::cout);
            const double margin = calcMarginByValue(item->calculateUnitCost(), item->getRecommendedPrice());
            std::cout << " | Рентаб.: " << std::fixed << std::setprecision(1) << margin << "%"
                << " | Макс. доля: " << AuditInspector::getDominantCostShare(*item) << "%\n";
        }
    }

    void CostSystemApp::addRecord() {
        if (!requireRole(UserRole::CALCULATOR)) return;
        const std::string code = readLineNonEmpty(std::cin, "Артикул: ");
        const std::string name = readLineNonEmpty(std::cin, "Наименование: ");
        const std::string cat = readLineNonEmpty(std::cin, "Категория: ");
        double mat = 0.0, lab = 0.0, ovh = 0.0, markupPct = 20.0, defectPct = 0.0;
        int vol = 100;
        std::cout << "Сырье: "; if (!readNumberSafe<double>(std::cin, mat, 0.0, 1e9)) throw ValidationException("сырье");
        std::cout << "ФОТ: "; if (!readNumberSafe<double>(std::cin, lab, 0.0, 1e9)) throw ValidationException("ФОТ");
        std::cout << "Накладные: "; if (!readNumberSafe<double>(std::cin, ovh, 0.0, 1e9)) throw ValidationException("накладные");
        std::cout << "Наценка (%): "; if (!readNumberSafe<double>(std::cin, markupPct, 0.0, 500.0)) throw ValidationException("наценка");
        std::cout << "Партия (шт.): "; if (!readNumberSafe<int>(std::cin, vol, 1, 10000000)) throw ValidationException("партия");
        std::cout << "Брак (%): "; if (!readNumberSafe<double>(std::cin, defectPct, 0.0, 94.0)) throw ValidationException("брак");
        const std::string notes = readLineNonEmpty(std::cin, "Примечание: ");

        catalog_.add(ProductFactory::createBatchRecord(
            code, name, cat, mat, lab, ovh, markupPct / 100.0, vol, defectPct / 100.0, notes));
        saveToTextFile();
        saveToBinaryFile();
        SystemLogger::getInstance().log("INFO", "Добавлена позиция " + code);
        std::cout << "Добавлено.\n";
    }

    void CostSystemApp::editRecord() {
        if (!requireRole(UserRole::CALCULATOR)) return;
        viewAllRecords();
        if (catalog_.empty()) return;
        int id = 0;
        std::cout << "ID: "; if (!readNumberSafe<int>(std::cin, id, 1, 100000000)) throw ValidationException("ID");
        auto* targetPtr = catalog_.findById(id);
        if (!targetPtr || !(*targetPtr)) { std::cout << "Не найдено.\n"; return; }
        BatchCostRecord& rec = *(*targetPtr);

        std::cout << "1 - статьи затрат, 2 - партия/брак, 3 - накладные (%): ";
        int mode = 0; if (!readNumberSafe<int>(std::cin, mode, 1, 3)) throw ValidationException("режим");
        if (mode == 1) {
            double mat = 0.0, lab = 0.0, ovh = 0.0;
            std::cout << "Сырье: "; if (!readNumberSafe<double>(std::cin, mat, 0.0, 1e9)) throw ValidationException("сырье");
            std::cout << "ФОТ: "; if (!readNumberSafe<double>(std::cin, lab, 0.0, 1e9)) throw ValidationException("ФОТ");
            std::cout << "Накладные: "; if (!readNumberSafe<double>(std::cin, ovh, 0.0, 1e9)) throw ValidationException("накладные");
            rec.updateCosts(mat, lab, ovh);
        }
        else if (mode == 2) {
            int vol = 100; double defectPct = 0.0;
            std::cout << "Партия: "; if (!readNumberSafe<int>(std::cin, vol, 1, 10000000)) throw ValidationException("партия");
            std::cout << "Брак (%): "; if (!readNumberSafe<double>(std::cin, defectPct, 0.0, 94.0)) throw ValidationException("брак");
            rec.setBatchVolume(vol);
            rec.setDefectRate(defectPct / 100.0);
        }
        else {
            double delta = 0.0;
            std::cout << "Изменение (%): "; if (!readNumberSafe<double>(std::cin, delta, -100.0, 500.0)) throw ValidationException("изменение");
            applyOverheadAdjustmentByRef(rec, delta);
        }
        saveToTextFile();
        saveToBinaryFile();
        SystemLogger::getInstance().log("INFO", "Обновлена позиция ID=" + std::to_string(id));
        std::cout << "Сохранено.\n";
    }

    void CostSystemApp::deleteRecord() {
        if (!requireRole(UserRole::CALCULATOR)) return;
        viewAllRecords();
        if (catalog_.empty()) return;
        int id = 0;
        std::cout << "ID: "; if (!readNumberSafe<int>(std::cin, id, 1, 100000000)) throw ValidationException("ID");
        if (catalog_.removeById(id)) {
            saveToTextFile();
            saveToBinaryFile();
            SystemLogger::getInstance().log("INFO", "Удалена позиция ID=" + std::to_string(id));
            std::cout << "Удалено.\n";
        }
        else {
            std::cout << "Не найдено.\n";
        }
    }

    void CostSystemApp::searchRecords() const {
        std::string q = readLineNonEmpty(std::cin, "Поиск: ");
        std::transform(q.begin(), q.end(), q.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const auto found = catalog_.filter([&q](const std::shared_ptr<BatchCostRecord>& item) {
            std::string hay = item->getCode() + " " + item->getName();
            std::transform(hay.begin(), hay.end(), hay.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return hay.find(q) != std::string::npos;
            });
        for (const auto& item : found) { item->printSummary(std::cout); std::cout << "\n"; }
    }

    void CostSystemApp::filterRecords() const {
        const std::string cat = readLineNonEmpty(std::cin, "Категория ('-' любая): ");
        double maxCost = 0.0;
        std::cout << "Макс. себестоимость ед.: ";
        if (!readNumberSafe<double>(std::cin, maxCost, 0.0, 1e12)) throw ValidationException("порог");
        const auto filtered = catalog_.filter([&](const std::shared_ptr<BatchCostRecord>& item) {
            return (cat == "-" || item->getCategory() == cat) && item->calculateUnitCost() <= maxCost;
            });
        for (const auto& item : filtered) { item->printSummary(std::cout); std::cout << "\n"; }
    }

    void CostSystemApp::sortRecords() {
        std::cout << "1 - себестоимость, 2 - прибыль, 3 - код: ";
        int mode = 0; if (!readNumberSafe<int>(std::cin, mode, 1, 3)) throw ValidationException("критерий");
        if (mode == 1) catalog_.sortBy([](const auto& a, const auto& b) { return a->calculateUnitCost() < b->calculateUnitCost(); });
        else if (mode == 2) catalog_.sortBy([](const auto& a, const auto& b) { return a->calculateBatchProfit() > b->calculateBatchProfit(); });
        else catalog_.sortBy([](const auto& a, const auto& b) { return a->getCode() < b->getCode(); });
        viewAllRecords();
    }

    void CostSystemApp::runPricingSimulation() {
        viewAllRecords();
        if (catalog_.empty()) return;
        int id = 0;
        std::cout << "ID: "; if (!readNumberSafe<int>(std::cin, id, 1, 100000000)) throw ValidationException("ID");
        auto* targetPtr = catalog_.findById(id);
        if (!targetPtr || !(*targetPtr)) { std::cout << "Не найдено.\n"; return; }
        const BatchCostRecord& rec = *(*targetPtr);

        std::cout << "1 - наценка (%), 2 - целевая рентабельность (%): ";
        int sChoice = 1; if (!readNumberSafe<int>(std::cin, sChoice, 1, 2)) throw ValidationException("стратегия");
        double param = 0.0;
        if (sChoice == 1) {
            pricingStrategy_ = std::make_unique<StandardMarkupStrategy>();
            std::cout << "Наценка (%): "; if (!readNumberSafe<double>(std::cin, param, 0.0, 500.0)) throw ValidationException("наценка");
        }
        else {
            pricingStrategy_ = std::make_unique<TargetMarginStrategy>();
            std::cout << "Рентабельность (%): "; if (!readNumberSafe<double>(std::cin, param, 0.0, 94.0)) throw ValidationException("рентабельность");
        }
        int qty = rec.getBatchVolume();
        std::cout << "Объем заказа: "; if (!readNumberSafe<int>(std::cin, qty, 1, 10000000)) throw ValidationException("объем");

        const double unitCost = rec.calculateUnitCost();
        const double price = pricingStrategy_->computePrice(rec, param);
        const double cost = round2(unitCost * qty);
        const double rev = round2(price * qty);
        std::cout << "Стратегия: " << pricingStrategy_->strategyName()
            << "\nСебестоимость ед.: " << formatCurrency(unitCost)
            << "\nЦена ед.: " << formatCurrency(price)
            << "\nЗатраты на заказ: " << formatCurrency(cost)
            << "\nВыручка: " << formatCurrency(rev)
            << "\nПрибыль: " << formatCurrency(round2(rev - cost)) << "\n";
    }

    void CostSystemApp::generateAndSaveReport() const {
        std::ofstream rep(reportPath_, std::ios::trunc);
        if (!rep.is_open()) throw FileStorageException("Не удалось открыть файл отчета: " + reportPath_);
        double totalBatchCost = 0.0, totalBatchProfit = 0.0;
        std::map<std::string, double> costByCategory;
        std::ostringstream body;
        body << "ОТЧЕТ ПО СЕБЕСТОИМОСТИ (" << authManager_.getCurrentUsername() << ")\n";
        for (const auto& item : catalog_.getAll()) {
            const double bCost = item->calculateBatchTotalCost();
            const double bProfit = item->calculateBatchProfit();
            totalBatchCost += bCost;
            totalBatchProfit += bProfit;
            costByCategory[item->getCategory()] += bCost;
            body << *item << "\n   -> Партия: " << formatCurrency(bCost) << " | Прибыль: " << formatCurrency(bProfit) << "\n";
        }
        for (const auto& kv : costByCategory) body << " * " << kv.first << ": " << formatCurrency(kv.second) << "\n";
        body << "ИТОГО себестоимость: " << formatCurrency(totalBatchCost)
            << " | ИТОГО прибыль: " << formatCurrency(totalBatchProfit) << "\n";
        const std::string text = body.str();
        std::cout << "\n" << text;
        rep << text;
        if (rep.fail()) throw FileStorageException("Ошибка записи отчета: " + reportPath_);
        SystemLogger::getInstance().log("INFO", "Сформирован отчет");
        std::cout << "Сохранено в " << reportPath_ << "\n";
    }

    void CostSystemApp::manageUsers() {
        if (!requireRole(UserRole::ADMIN)) return;
        const std::string l = readLineNonEmpty(std::cin, "Новый логин: ");
        const std::string p = readLineNonEmpty(std::cin, "Пароль (>=4): ");
        int r = 1;
        std::cout << "Роль (1-наблюдатель, 2-калькулятор, 3-админ): ";
        if (!readNumberSafe<int>(std::cin, r, 1, 3)) throw ValidationException("роль");
        authManager_.registerUser(l, p, static_cast<UserRole>(r));
        SystemLogger::getInstance().log("INFO", "Создан пользователь " + l);
        std::cout << "Создано.\n";
    }

} // namespace cost_calc