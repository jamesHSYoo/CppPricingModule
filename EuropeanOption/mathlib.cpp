#include "mathlib.hpp"

#include <cmath>
#include <stdexcept>

namespace european_option {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kInvSqrt2 = 0.70710678118654752440;
}  // namespace

double norm_cdf(double z) { return 0.5 * std::erfc(-z * kInvSqrt2); }

double BoxMuller::next() {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    // u1 은 (0, 1] 이어야 log(u1) 이 유한 (책은 u1 == 0 이면 다시 뽑음)
    const double u1 = 1.0 - uniform_(rng_);
    const double u2 = uniform_(rng_);
    const double radius = std::sqrt(-2.0 * std::log(u1));
    spare_ = radius * std::sin(2.0 * kPi * u2);  // 다음 호출에 사용
    has_spare_ = true;
    return radius * std::cos(2.0 * kPi * u2);
}

std::vector<double> solve_tridiagonal(const std::vector<double>& lower, std::vector<double> diag,
                                      const std::vector<double>& upper, std::vector<double> rhs) {
    const size_t n = diag.size();
    if (n == 0 || lower.size() != n || upper.size() != n || rhs.size() != n) {
        throw std::invalid_argument("solve_tridiagonal: size mismatch");
    }
    // 전진소거: k 행으로 k+1 행의 lower 를 없앤다
    for (size_t k = 0; k + 1 < n; ++k) {
        if (diag[k] == 0.0) throw std::runtime_error("matrix is singular in solve_tridiagonal");
        const double ratio = -lower[k + 1] / diag[k];
        diag[k + 1] += ratio * upper[k];
        rhs[k + 1] += ratio * rhs[k];
    }
    if (diag[n - 1] == 0.0) throw std::runtime_error("matrix is singular in solve_tridiagonal");
    // 후진대입: 각 행에 미지수 1개(x[i]), 기지수 1개(x[i+1])
    std::vector<double> x(n);
    x[n - 1] = rhs[n - 1] / diag[n - 1];
    for (size_t i = n - 1; i-- > 0;) x[i] = (rhs[i] - upper[i] * x[i + 1]) / diag[i];
    return x;
}

}  // namespace european_option
