#include "Entities.hpp"
#include "Exceptions.hpp"
#include "Utils.hpp"
#include <algorithm>
#include <cstring>
#include <iomanip>

namespace cost_calc {

    int ProductItem::s_nextId = 1;

    void RawNotesBuffer::copyFrom(const char* src) {
        const char* safe = src ? src : "";
        capacity_ = std::strlen(safe) + 1;
        buffer_ = new char[capacity_];
        std::memcpy(buffer_, safe, capacity_);
    }

    RawNotesBuffer::RawNotesBuffer(const char* text) : buffer_(nullptr), capacity_(0) { copyFrom(text); }
    RawNotesBuffer::RawNotesBuffer(const RawNotesBuffer& other) : buffer_(nullptr), capacity_(0) { copyFrom(other.buffer_); }
    RawNotesBuffer& RawNotesBuffer::operator=(const RawNotesBuffer& other) {
        if (this != &other) {
            delete[] buffer_;
            copyFrom(other.buffer_);
        }
        return *this;
    }
    RawNotesBuffer::~RawNotesBuffer() { delete[] buffer_; buffer_ = nullptr; capacity_ = 0; }
    void RawNotesBuffer::setText(const std::string& text) { delete[] buffer_; copyFrom(text.c_str()); }
    const char* RawNotesBuffer::c_str() const noexcept { return buffer_ ? buffer_ : ""; }
    size_t RawNotesBuffer::getCapacity() const noexcept { return capacity_; }

    Entity::Entity(int id, const std::string& code) : id_(id), code_(code) {
        if (id_ <= 0) throw ValidationException("Идентификатор сущности должен быть положительным числом.");
        setCode(code);
    }
    void Entity::setCode(const std::string& code) {
        if (code.empty()) throw ValidationException("Артикул/код не может быть пустым.");
        code_ = code;
    }

    CostComponent::CostComponent(int id, const std::string& code, const std::string& name, const std::string& category)
        : Entity(id, code), name_(name), category_(category) {
        setName(name);
        setCategory(category);
    }
    void CostComponent::setName(const std::string& name) {
        if (name.empty()) throw ValidationException("Наименование позиции не может быть пустым.");
        name_ = name;
    }
    void CostComponent::setCategory(const std::string& category) {
        if (category.empty()) throw ValidationException("Категория продукции не может быть пустой.");
        category_ = category;
    }

    ProductItem::ProductItem()
        : CostComponent(1, "PRD-000", "Базовое изделие", "Общая"),
        materialCost_(0.0), laborCost_(0.0), overheadCost_(0.0), markupRate_(0.2), notes_("") {
    }

    ProductItem::ProductItem(int id, const std::string& code, const std::string& name,
        const std::string& category, double materialCost,
        double laborCost, double overheadCost, double markupRate,
        const std::string& notes)
        : CostComponent(id, code, name, category),
        materialCost_(0.0), laborCost_(0.0), overheadCost_(0.0), markupRate_(0.0), notes_(notes.c_str()) {
        setMaterialCost(materialCost);
        setLaborCost(laborCost);
        setOverheadCost(overheadCost);
        setMarkupRate(markupRate);
        if (id >= s_nextId) s_nextId = id + 1;
    }

    void ProductItem::syncNextId(int maxExistingId) noexcept {
        if (maxExistingId >= s_nextId) s_nextId = maxExistingId + 1;
    }
    void ProductItem::setMaterialCost(double val) {
        if (val < 0.0) throw ValidationException("Затраты на сырье и материалы не могут быть отрицательными.");
        materialCost_ = round2(val);
    }
    void ProductItem::setLaborCost(double val) {
        if (val < 0.0) throw ValidationException("Затраты на оплату труда не могут быть отрицательными.");
        laborCost_ = round2(val);
    }
    void ProductItem::setOverheadCost(double val) {
        if (val < 0.0) throw ValidationException("Накладные расходы не могут быть отрицательными.");
        overheadCost_ = round2(val);
    }
    void ProductItem::setMarkupRate(double val) {
        if (val < 0.0 || val > 5.0) throw ValidationException("Наценка должна быть в диапазоне от 0.0 до 5.0.");
        markupRate_ = val;
    }
    void ProductItem::setNotes(const std::string& notes) { notes_.setText(notes); }

    void ProductItem::updateCosts(double material, double labor, double overhead) {
        setMaterialCost(material);
        setLaborCost(labor);
        setOverheadCost(overhead);
    }
    void ProductItem::updateCosts(double overheadPercentDelta) {
        const double factor = 1.0 + (overheadPercentDelta / 100.0);
        if (factor < 0.0) throw ValidationException("Снижение накладных расходов не может превышать 100%.");
        setOverheadCost(overheadCost_ * factor);
    }

    double ProductItem::calculateUnitCost() const { return round2(materialCost_ + laborCost_ + overheadCost_); }
    double ProductItem::getRecommendedPrice() const { return round2(calculateUnitCost() * (1.0 + markupRate_)); }

    void ProductItem::printSummary(std::ostream& os) const {
        os << "[" << getTypeName() << "] ID=" << id_
            << " | Код: " << code_ << " | Наименование: " << name_
            << " | Категория: " << category_
            << " | Себестоимость ед.: " << std::fixed << std::setprecision(2) << calculateUnitCost()
            << " | Реком. цена: " << getRecommendedPrice();
    }

    ProductItem ProductItem::operator+(const ProductItem& other) const {
        ProductItem combined = *this;
        combined.id_ = s_nextId++;
        combined.code_ = code_ + "+" + other.code_;
        combined.name_ = name_ + " + " + other.name_;
        combined.materialCost_ = round2(materialCost_ + other.materialCost_);
        combined.laborCost_ = round2(laborCost_ + other.laborCost_);
        combined.overheadCost_ = round2(overheadCost_ + other.overheadCost_);
        combined.setNotes(std::string(notes_.c_str()) + "; " + other.notes_.c_str());
        return combined;
    }
    bool ProductItem::operator==(const ProductItem& other) const noexcept { return code_ == other.code_; }

    std::ostream& operator<<(std::ostream& os, const ProductItem& item) {
        os << "ID: " << item.id_ << " | Артикул: " << item.code_ << " | Название: " << item.name_
            << " | Категория: " << item.category_
            << " | Сырье: " << std::fixed << std::setprecision(2) << item.materialCost_
            << " | ФОТ: " << item.laborCost_ << " | Накладные: " << item.overheadCost_
            << " | Себестоимость: " << item.calculateUnitCost()
            << " | Цена: " << item.getRecommendedPrice()
            << " | Примечание: " << item.notes_.c_str();
        return os;
    }

    std::istream& operator>>(std::istream& is, ProductItem& item) {
        int id = 0;
        double mat = 0.0, lab = 0.0, ovh = 0.0, markup = 0.2;
        std::string code, category, name, notes;
        if (!(is >> id >> code >> mat >> lab >> ovh >> markup)) {
            is.setstate(std::ios::failbit);
            return is;
        }
        std::getline(is >> std::ws, category, '|');
        std::getline(is, name, '|');
        std::getline(is, notes);
        item.id_ = id;
        item.setCode(code);
        item.setName(name);
        item.setCategory(category);
        item.updateCosts(mat, lab, ovh);
        item.setMarkupRate(markup);
        item.setNotes(notes);
        return is;
    }

    BatchCostRecord::BatchCostRecord() : ProductItem(), batchVolume_(100), defectRate_(0.0) {}
    BatchCostRecord::BatchCostRecord(int id, const std::string& code, const std::string& name,
        const std::string& category, double materialCost,
        double laborCost, double overheadCost, double markupRate,
        int batchVolume, double defectRate, const std::string& notes)
        : ProductItem(id, code, name, category, materialCost, laborCost, overheadCost, markupRate, notes),
        batchVolume_(100), defectRate_(0.0) {
        setBatchVolume(batchVolume);
        setDefectRate(defectRate);
    }

    void BatchCostRecord::setBatchVolume(int volume) {
        if (volume <= 0) throw ValidationException("Объем партии должен быть больше нуля.");
        batchVolume_ = volume;
    }
    void BatchCostRecord::setDefectRate(double rate) {
        if (rate < 0.0 || rate >= 0.95) throw ValidationException("Доля брака должна быть в диапазоне от 0.0 до 0.95.");
        defectRate_ = rate;
    }

    double BatchCostRecord::calculateUnitCost() const {
        return round2(ProductItem::calculateUnitCost() / (1.0 - defectRate_));
    }
    double BatchCostRecord::calculateBatchTotalCost() const {
        return round2(calculateUnitCost() * static_cast<double>(batchVolume_));
    }
    double BatchCostRecord::calculateBatchExpectedRevenue() const {
        return round2(getRecommendedPrice() * static_cast<double>(batchVolume_));
    }
    double BatchCostRecord::calculateBatchProfit() const {
        return round2(calculateBatchExpectedRevenue() - calculateBatchTotalCost());
    }

    void BatchCostRecord::printSummary(std::ostream& os) const {
        os << "[" << getTypeName() << "] #" << id_ << " (" << code_ << ") \"" << name_ << "\""
            << " | Кат.: " << category_ << " | Партия: " << batchVolume_ << " шт."
            << " | Брак: " << std::fixed << std::setprecision(1) << (defectRate_ * 100.0) << "%"
            << " | Себест. ед.: " << std::setprecision(2) << calculateUnitCost()
            << " | Цена ед.: " << getRecommendedPrice()
            << " | Себест. партии: " << calculateBatchTotalCost()
            << " | Прибыль партии: " << calculateBatchProfit();
    }

    double AuditInspector::getDominantCostShare(const ProductItem& item) {
        const double total = item.materialCost_ + item.laborCost_ + item.overheadCost_;
        if (total <= 0.0) return 0.0;
        const double maxPart = std::max({ item.materialCost_, item.laborCost_, item.overheadCost_ });
        return round2((maxPart / total) * 100.0);
    }

    std::shared_ptr<BatchCostRecord> ProductFactory::createBatchRecord(
        const std::string& code, const std::string& name, const std::string& category,
        double material, double labor, double overhead, double markup,
        int volume, double defectRate, const std::string& notes) {
        const int newId = ProductItem::getNextId();
        ProductItem::syncNextId(newId);
        return std::make_shared<BatchCostRecord>(
            newId, code, name, category, material, labor, overhead, markup, volume, defectRate, notes);
    }

} // namespace cost_calc