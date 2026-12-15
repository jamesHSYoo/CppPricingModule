// european_option_price: 공개 C 함수 구현 (선언과 인자 설명은 european_option_api.h).
//
// 책 main.cpp(인쇄 251~252쪽)가 하던 일 — CIndex/CYield/CProduct 를 만들고 CPrice 로 계산 — 을
// 함수 인자로 받은 값으로 한다.

#define EUROPEAN_OPTION_BUILD
#include "european_option_api.h"

#include <cmath>
#include <stdexcept>
#include <string>

#include "c_guard.hpp"
#include "market.hpp"
#include "price.hpp"

namespace {

using namespace european_option;

OptionType to_option_type(int32_t option_type) {
    if (option_type == EO_CALL) return OptionType::Call;
    if (option_type == EO_PUT) return OptionType::Put;
    throw std::invalid_argument("option_type must be 1 (call) or -1 (put), got " + std::to_string(option_type));
}

template <class T>
void require_range(T value, T min, T max, const char* name) {
    if (value < min || value > max) {
        throw std::invalid_argument(std::string(name) + " must be in [" + std::to_string(min) + ", " +
                                    std::to_string(max) + "], got " + std::to_string(value));
    }
}

double price(int32_t option_type, double spot, double strike, double maturity, double rate, double dividend,
             double volatility, int32_t method, int32_t n_step, int64_t n_sim, int32_t n_spot, uint64_t seed) {
    const Index index{spot, volatility, dividend};
    const Yield yield{rate};
    const Product product{to_option_type(option_type), strike, maturity};

    switch (method) {
        case EO_METHOD_ANALYTIC:
            return black_scholes_price(index, yield, product);
        case EO_METHOD_MONTE_CARLO:
            require_range<int64_t>(n_sim, 1, EO_MAX_N_SIM, "n_sim");
            return simulation_price(index, yield, product, static_cast<long>(n_sim), seed);
        case EO_METHOD_BINOMIAL:
            require_range<int32_t>(n_step, 1, EO_MAX_N_STEP, "n_step");
            return binomial_tree_price(index, yield, product, n_step);
        case EO_METHOD_LOGNORMAL_BINOMIAL:
            require_range<int32_t>(n_step, 1, EO_MAX_N_STEP, "n_step");
            return lognormal_binomial_tree_price(index, yield, product, n_step);
        case EO_METHOD_TRINOMIAL:
            require_range<int32_t>(n_step, 1, EO_MAX_N_STEP, "n_step");
            return trinomial_tree_price(index, yield, product, n_step);
        case EO_METHOD_IMPLICIT_FDM:
            require_range<int32_t>(n_step, 1, EO_MAX_N_STEP, "n_step");
            require_range<int32_t>(n_spot, EO_MIN_N_SPOT, EO_MAX_N_SPOT, "n_spot");
            return implicit_fdm_price(index, yield, product, n_step, n_spot);
        default:
            throw std::invalid_argument("method must be 0~5 (analytic, monte_carlo, binomial, lognormal_binomial, "
                                        "trinomial, implicit_fdm), got " + std::to_string(method));
    }
}

}  // namespace

extern "C" EO_API int32_t european_option_price(int32_t option_type, double spot, double strike, double maturity,
                                                double rate, double dividend, double volatility, int32_t method,
                                                int32_t n_step, int64_t n_sim, int32_t n_spot, uint64_t seed,
                                                double* out_price, char* err_buf, int32_t err_len) {
    return cppmodule::guarded(err_buf, err_len, [&] {
        if (out_price == nullptr) throw std::invalid_argument("out_price is null");
        const double p = price(option_type, spot, strike, maturity, rate, dividend, volatility, method, n_step, n_sim,
                               n_spot, seed);
        if (!std::isfinite(p)) throw std::runtime_error("result is not a finite number");
        *out_price = p;
    });
}
