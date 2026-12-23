#pragma once

#include "Entities.hpp"
#include <string>

namespace cost_calc {

    class IPricingStrategy {
    public:
        virtual ~IPricingStrategy() = default;
        virtual std::string strategyName() const = 0;
        virtual double computePrice(const BatchCostRecord& record, double parameter) const = 0;
    };

    class StandardMarkupStrategy : public IPricingStrategy {
    public:
        std::string strategyName() const override { return "Наценка на себестоимость (%)"; }
        double computePrice(const BatchCostRecord& record, double markupPercent) const override;
    };

    class TargetMarginStrategy : public IPricingStrategy {
    public:
        std::string strategyName() const override { return "Целевая рентабельность продаж (%)"; }
        double computePrice(const BatchCostRecord& record, double targetMarginPercent) const override;
    };

} // namespace cost_calc