#include "model.hpp"

#include <map>
#include <optional>
#include <ranges>

// ============================================================================

using namespace model;

bool LinearExpr::is_constant() const noexcept
{
    return this->terms.empty();
}

LinearExpr LinearExpr::operator+(const LinearExpr& other) const noexcept
{
    auto it_this = this->terms.cbegin();
    auto it_other = other.terms.cbegin();
    LinearExpr res;
    res.constant = this->constant + other.constant;

    // iterate over terms and add
    while (it_this != this->terms.cend() && it_other != other.terms.cend()) {
        if (it_this->first != it_other->first) {
            // Not equivalent, thus we solve the smaller one first
            // Think of this like merging 2 linked lists, since the
            // order gives us a nice way to iterate
            auto& it = it_this->first < it_other->first ? it_this : it_other;
            res.terms.emplace(it->first, it->second);
            it++;
        }
        else {
            // Add both together
            std::int64_t coef = it_this->second + it_other->second;
            if (coef != 0) {
                res.terms.emplace_hint(res.terms.end(), it_this->first, coef);
            }
            it_this++;
            it_other++;
        }
    }

    // One of them must then be empty
    auto& it = it_this == this->terms.cend() ? it_other : it_this;
    auto it_end =
        it_this == this->terms.cend() ? other.terms.cend() : this->terms.cend();
    while (it != it_end) {
        res.terms.emplace(it->first, it->second);
        it++;
    }

    return res;
}

LinearExpr LinearExpr::operator-(const LinearExpr& other) const noexcept
{
    return *this + other * -1;
}

std::optional<LinearExpr>
LinearExpr::operator*(const LinearExpr& other) const noexcept
{
    if (!this->is_constant() && !other.is_constant()) {
        return std::nullopt;
    }

    return this->is_constant() ? other * this->constant
                               : *this * other.constant;
}

LinearExpr LinearExpr::operator*(const std::int64_t scale) const noexcept
{
    LinearExpr res;
    if (scale == 0) {
        return res;
    }
    res.constant = this->constant * scale;

    res.terms.insert_range(
        this->terms | std::views::transform([scale](const auto& term) {
            return std::pair{term.first, term.second * scale};
        }));

    return res;
}

std::optional<LinearExpr> LinearExpr::substitue(
    const std::map<Symbol, LinearExpr>& replacements) const noexcept
{
    LinearExpr res;
    res.constant = this->constant;
    for (const auto& [sym, coef] : this->terms) {
        auto it = replacements.find(sym);
        if (it == replacements.end()) {
            return std::nullopt;
        }
        res = res + it->second * coef;
    }
    return res;
}

// ============================================================================
