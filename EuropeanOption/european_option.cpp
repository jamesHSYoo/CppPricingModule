#include "european_option.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

namespace european_option {
namespace {

constexpr double kInvSqrt2 = 0.70710678118654752440;
constexpr double kInvSqrt2Pi = 0.39894228040143267794;

double norm_cdf(double x) { return 0.5 * std::erfc(-x * kInvSqrt2); }
double norm_pdf(double x) { return kInvSqrt2Pi * std::exp(-0.5 * x * x); }

void require_positive(double v, const char* name) {
    if (!(std::isfinite(v) && v > 0.0)) throw std::invalid_argument(std::string(name) + " must be > 0");
}
void require_finite(double v, const char* name) {
    if (!std::isfinite(v)) throw std::invalid_argument(std::string(name) + " must be a finite number");
}

}  // namespace

Result price(const Params& p) {
    require_positive(p.spot, "spot");
    require_positive(p.strike, "strike");
    require_positive(p.maturity, "maturity");
    require_positive(p.volatility, "volatility");
    require_finite(p.rate, "rate");
    require_finite(p.dividend, "dividend");

    const double s = p.spot, k = p.strike, t = p.maturity, r = p.rate, q = p.dividend, v = p.volatility;
    const double sqrt_t = std::sqrt(t);
    const double vol_sqrt_t = v * sqrt_t;
    const double d1 = (std::log(s / k) + (r - q + 0.5 * v * v) * t) / vol_sqrt_t;
    const double d2 = d1 - vol_sqrt_t;
    const double df_r = std::exp(-r * t);
    const double df_q = std::exp(-q * t);
    const double pdf_d1 = norm_pdf(d1);

    Result out{};
    out.gamma = df_q * pdf_d1 / (s * vol_sqrt_t);
    out.vega = s * df_q * pdf_d1 * sqrt_t;
    const double theta_common = -s * df_q * pdf_d1 * v / (2.0 * sqrt_t);

    if (p.type == OptionType::Call) {
        const double nd1 = norm_cdf(d1), nd2 = norm_cdf(d2);
        out.price = s * df_q * nd1 - k * df_r * nd2;
        out.delta = df_q * nd1;
        out.theta = theta_common - r * k * df_r * nd2 + q * s * df_q * nd1;
        out.rho = k * t * df_r * nd2;
    } else {
        const double nmd1 = norm_cdf(-d1), nmd2 = norm_cdf(-d2);
        out.price = k * df_r * nmd2 - s * df_q * nmd1;
        out.delta = -df_q * nmd1;
        out.theta = theta_common + r * k * df_r * nmd2 - q * s * df_q * nmd1;
        out.rho = -k * t * df_r * nmd2;
    }
    return out;
}

}  // namespace european_option
