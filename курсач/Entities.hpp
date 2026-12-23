#ifndef COST_CALC_ENTITIES_HPP
#define COST_CALC_ENTITIES_HPP

#include <cstddef>
#include <iostream>
#include <memory>
#include <string>

namespace cost_calc {

    class RawNotesBuffer {
    private:
        char* buffer_;
        size_t capacity_;
        void copyFrom(const char* src);
    public:
        explicit RawNotesBuffer(const char* text = "");
        RawNotesBuffer(const RawNotesBuffer& other);
        RawNotesBuffer& operator=(const RawNotesBuffer& other);
        ~RawNotesBuffer();

        void setText(const std::string& text);
        const char* c_str() const noexcept;
        size_t getCapacity() const noexcept;
    };

    class Entity {
    protected:
        int id_;
        std::string code_;
    public:
        Entity(int id, const std::string& code);
        virtual ~Entity() = default;

        int getId() const noexcept { return id_; }
        const std::string& getCode() const noexcept { return code_; }
        void setCode(const std::string& code);

        virtual std::string getTypeName() const = 0;
        virtual void printSummary(std::ostream& os) const = 0;
    };

    class CostComponent : public Entity {
    protected:
        std::string name_;
        std::string category_;
    public:
        CostComponent(int id, const std::string& code, const std::string& name, const std::string& category);
        ~CostComponent() override = default;

        const std::string& getName() const noexcept { return name_; }
        const std::string& getCategory() const noexcept { return category_; }
        void setName(const std::string& name);
        void setCategory(const std::string& category);

        virtual double calculateUnitCost() const = 0;
        virtual double getRecommendedPrice() const = 0;
    };

    class ProductItem : public CostComponent {
    private:
        static int s_nextId;
        double materialCost_;
        double laborCost_;
        double overheadCost_;
        double markupRate_;
        RawNotesBuffer notes_;
    public:
        ProductItem();
        ProductItem(int id, const std::string& code, const std::string& name,
            const std::string& category, double materialCost,
            double laborCost, double overheadCost, double markupRate,
            const std::string& notes = "");
        ~ProductItem() override = default;

        static int getNextId() noexcept { return s_nextId; }
        static void syncNextId(int maxExistingId) noexcept;

        double getMaterialCost() const noexcept { return materialCost_; }
        double getLaborCost() const noexcept { return laborCost_; }
        double getOverheadCost() const noexcept { return overheadCost_; }
        double getMarkupRate() const noexcept { return markupRate_; }
        std::string getNotes() const { return std::string(notes_.c_str()); }

        void setMaterialCost(double val);
        void setLaborCost(double val);
        void setOverheadCost(double val);
        void setMarkupRate(double val);
        void setNotes(const std::string& notes);

        void updateCosts(double material, double labor, double overhead);
        void updateCosts(double overheadPercentDelta);

        std::string getTypeName() const override { return "Изделие"; }
        double calculateUnitCost() const override;
        double getRecommendedPrice() const override;
        void printSummary(std::ostream& os) const override;

        ProductItem operator+(const ProductItem& other) const;
        bool operator==(const ProductItem& other) const noexcept;

        friend std::ostream& operator<<(std::ostream& os, const ProductItem& item);
        friend std::istream& operator>>(std::istream& is, ProductItem& item);
        friend class AuditInspector;
    };

    class BatchCostRecord : public ProductItem {
    private:
        int batchVolume_;
        double defectRate_;
    public:
        BatchCostRecord();
        BatchCostRecord(int id, const std::string& code, const std::string& name,
            const std::string& category, double materialCost,
            double laborCost, double overheadCost, double markupRate,
            int batchVolume, double defectRate, const std::string& notes = "");
        ~BatchCostRecord() override = default;

        int getBatchVolume() const noexcept { return batchVolume_; }
        double getDefectRate() const noexcept { return defectRate_; }
        void setBatchVolume(int volume);
        void setDefectRate(double rate);

        double calculateUnitCost() const override;
        double calculateBatchTotalCost() const;
        double calculateBatchExpectedRevenue() const;
        double calculateBatchProfit() const;

        std::string getTypeName() const override { return "Партия продукции"; }
        void printSummary(std::ostream& os) const override;
    };

    class AuditInspector {
    public:
        static double getDominantCostShare(const ProductItem& item);
    };

    class ProductFactory {
    public:
        static std::shared_ptr<BatchCostRecord> createBatchRecord(
            const std::string& code, const std::string& name, const std::string& category,
            double material, double labor, double overhead, double markup,
            int volume, double defectRate, const std::string& notes);
    };

} // namespace cost_calc

#endif