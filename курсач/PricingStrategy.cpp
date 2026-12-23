#include "PricingStrategy.hpp"
#include "Exceptions.hpp"
#include "Utils.hpp"

namespace cost_calc {

    double StandardMarkupStrategy::computePrice(const BatchCostRecord& record, double markupPercent) const {
        if (markupPercent < 0.0 || markupPercent > 500.0) {
            throw ValidationException("Процент наценки должен быть в диапазоне 0..500%.");
        }
        return round2(record.calculateUnitCost() * (1.0 + markupPercent / 100.0));
    }

    double TargetMarginStrategy::computePrice(const BatchCostRecord& record, double targetMarginPercent) const {
        if (targetMarginPercent < 0.0 || targetMarginPercent >= 95.0) {
            throw ValidationException("Целевая маржинальность должна быть меньше 95%.");
        }
        return round2(record.calculateUnitCost() / (1.0 - targetMarginPercent / 100.0));
    }

} // namespace cost_calc