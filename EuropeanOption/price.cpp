#include "price.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "mathlib.hpp"

namespace european_option {

namespace {

void require_positive(double v, const char* name) {
    if (!(std::isfinite(v) && v > 0.0)) throw std::invalid_argument(std::string(name) + " must be > 0");
}
void require_finite(double v, const char* name) {
    if (!std::isfinite(v)) throw std::invalid_argument(std::string(name) + " must be a finite number");
}
void require_probability(double p, const char* name) {
    if (!(p >= 0.0 && p <= 1.0)) {
        throw std::runtime_error(std::string(name) + " = " + std::to_string(p) +
                                 " is outside [0, 1]; increase n_step");
    }
}

double payoff(int iop, double s, double strike) { return std::max(iop * (s - strike), 0.0); }

}  // namespace

void validate(const Index& index, const Yield& yield, const Product& product) {
    require_positive(index.spot, "spot");
    require_positive(product.strike, "strike");
    require_positive(product.maturity, "maturity");
    require_positive(index.vol, "volatility");
    require_finite(index.dividend, "dividend");
    require_finite(yield.riskfree, "rate");
}

double black_scholes_price(const Index& index, const Yield& yield, const Product& product) {
    validate(index, yield, product);
    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double d1 = (std::log(s / x) + (r - q + 0.5 * sigma * sigma) * t) / (sigma * std::sqrt(t));
    const double d2 = d1 - sigma * std::sqrt(t);
    return iop * (s * std::exp(-q * t) * norm_cdf(iop * d1) - x * std::exp(-r * t) * norm_cdf(iop * d2));
}

double simulation_price(const Index& index, const Yield& yield, const Product& product, long n_sim,
                        std::uint64_t seed) {
    validate(index, yield, product);
    if (n_sim < 1) throw std::invalid_argument("n_sim must be >= 1");
    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double mudt = (r - q - 0.5 * sigma * sigma) * t;
    const double ssqrtdt = sigma * std::sqrt(t);
    BoxMuller rand(seed);
    double sum = 0.0;
    for (long i = 0; i < n_sim; ++i) {
        const double st = s * std::exp(mudt + ssqrtdt * rand.next());  // 만기 주가 생성
        sum += payoff(iop, st, x);                                      // 만기 payoff
    }
    return (sum / static_cast<double>(n_sim)) * std::exp(-r * t);  // payoff 평균을 현가
}

double binomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step) {
    validate(index, yield, product);
    if (n_step < 1) throw std::invalid_argument("n_step must be >= 1");
    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double dt = t / n_step;
    const double up = std::exp(sigma * std::sqrt(dt));
    const double down = 1.0 / up;
    const double pu = (std::exp((r - q) * dt) - down) / (up - down);  // up 확률
    const double pd = 1.0 - pu;                                       // down 확률
    require_probability(pu, "binomial up probability");

    // 만기 주가: 가장 높은 주가부터 down² 씩 낮춤
    std::vector<double> cv(n_step + 1);
    double sp = s * std::pow(up, n_step);
    for (int i = 0; i <= n_step; ++i) {
        cv[i] = payoff(iop, sp, x);
        sp *= down * down;
    }
    // 만기에서부터 backward induction
    const double dfactor = std::exp(-r * dt);
    for (int i = n_step - 1; i >= 0; --i) {
        for (int j = 0; j <= i; ++j) cv[j] = (pu * cv[j] + pd * cv[j + 1]) * dfactor;
    }
    return cv[0];
}

double lognormal_binomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step) {
    validate(index, yield, product);
    if (n_step < 1) throw std::invalid_argument("n_step must be >= 1");
    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double dt = t / n_step;
    const double nu = r - q - 0.5 * sigma * sigma;
    const double dx = std::sqrt(sigma * sigma * dt + nu * nu * dt * dt);
    const double pu = 0.5 + 0.5 * nu * dt / dx;  // up 확률
    const double pd = 1.0 - pu;                  // down 확률
    require_probability(pu, "lognormal binomial up probability");

    std::vector<double> cv(n_step + 1);
    for (int i = 0; i <= n_step; ++i) cv[i] = payoff(iop, s * std::exp((n_step - 2 * i) * dx), x);

    const double dfactor = std::exp(-r * dt);
    for (int i = n_step - 1; i >= 0; --i) {
        for (int j = 0; j <= i; ++j) cv[j] = (pu * cv[j] + pd * cv[j + 1]) * dfactor;
    }
    return cv[0];
}

double trinomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step) {
    validate(index, yield, product);
    if (n_step < 1) throw std::invalid_argument("n_step must be >= 1");
    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double dt = t / n_step;
    const double dx = sigma * std::sqrt(3.0 * dt);
    const double nu = r - q - 0.5 * sigma * sigma;
    const double var = (sigma * sigma * dt + nu * nu * dt * dt) / (dx * dx);
    const double pu = 0.5 * (var + nu * dt / dx);  // up 확률
    const double pd = 0.5 * (var - nu * dt / dx);  // down 확률
    const double pm = 1.0 - pu - pd;               // middle 확률
    require_probability(pu, "trinomial up probability");
    require_probability(pd, "trinomial down probability");
    require_probability(pm, "trinomial middle probability");

    const int nodes = 2 * n_step + 1;
    std::vector<double> cv(nodes);
    for (int i = 0; i < nodes; ++i) cv[i] = payoff(iop, s * std::exp((n_step - i) * dx), x);

    const double dfactor = std::exp(-r * dt);
    for (int i = n_step - 1; i >= 0; --i) {
        for (int j = 0; j < 2 * i + 1; ++j) cv[j] = (pu * cv[j] + pm * cv[j + 1] + pd * cv[j + 2]) * dfactor;
    }
    return cv[0];
}

double implicit_fdm_price(const Index& index, const Yield& yield, const Product& product, int n_step, int n_spot,
                          int* used_n_spot) {
    validate(index, yield, product);
    if (n_step < 1) throw std::invalid_argument("n_step must be >= 1");
    if (n_spot < 5) throw std::invalid_argument("n_spot must be >= 5");
    if (n_spot % 2 == 0) ++n_spot;  // 평가 주가를 격자 가운데 둔다
    if (used_n_spot) *used_n_spot = n_spot;

    const double s = index.spot, x = product.strike, r = yield.riskfree, q = index.dividend;
    const double sigma = index.vol, t = product.maturity;
    const int iop = option_sign(product.type);

    const double dt = t / n_step;
    const double dx = sigma * std::sqrt(3.0 * dt);
    const int mid = (n_spot - 1) / 2;

    // 주가 격자: 0 번이 가장 높은 주가, mid 번이 평가 주가 S
    std::vector<double> sp(n_spot);
    for (int i = 0; i < n_spot; ++i) sp[i] = s * std::exp((mid - i) * dx);

    // 로그주가 기준 암묵적 차분 계수 (i-1: 높은 주가 쪽, i+1: 낮은 주가 쪽)
    const double nu = r - q - 0.5 * sigma * sigma;
    const double a = sigma * sigma / (dx * dx);
    const double pu = -0.5 * dt * (a + nu / dx);
    const double pm = 1.0 + dt * (a + r);
    const double pd = -0.5 * dt * (a - nu / dx);

    // 경계조건 (주가 끝에서의 기울기)
    //   call: S 가 충분히 크면 Delta = 1  → V[0] - V[1] = S[0] - S[1],   S 가 충분히 작으면 Delta = 0
    //   put : S 가 충분히 크면 Delta = 0,  S 가 충분히 작으면 Delta = -1 → V[n-2] - V[n-1] = -(S[n-2] - S[n-1])
    // 책은 bu, bd 를 경계 노드 값으로 넣지만, 여기서는 위 기울기 조건을 행렬 첫·끝 행에 반영한다.
    // (격자 끝이 평가 주가에서 충분히 멀면 두 방식의 결과 차이는 없다)
    const double bu = (iop == 1) ? sp[0] - sp[1] : 0.0;
    const double bd = (iop == 1) ? 0.0 : -(sp[n_spot - 2] - sp[n_spot - 1]);

    // 내부 노드 1 .. n_spot-2 (m 개)의 삼중대각 행렬
    const int m = n_spot - 2;
    std::vector<double> lower(m, pu), diag(m, pm), upper(m, pd);
    diag[0] += pu;      // V[0] = V[1] + bu
    diag[m - 1] += pd;  // V[n-1] = V[n-2] - bd

    // 만기 경계조건 (terminal condition)
    std::vector<double> cv(n_spot);
    for (int i = 0; i < n_spot; ++i) cv[i] = payoff(iop, sp[i], x);

    // 만기에서부터 backward induction: 매 단계 삼중대각 연립방정식 풀이
    std::vector<double> known(m);
    for (int step = n_step - 1; step >= 0; --step) {
        for (int i = 0; i < m; ++i) known[i] = cv[i + 1];
        known[0] -= pu * bu;
        known[m - 1] += pd * bd;
        const std::vector<double> unknown = solve_tridiagonal(lower, diag, upper, known);
        for (int i = 0; i < m; ++i) cv[i + 1] = unknown[i];
        cv[0] = cv[1] + bu;
        cv[n_spot - 1] = cv[n_spot - 2] - bd;
    }
    return cv[mid];
}

}  // namespace european_option
