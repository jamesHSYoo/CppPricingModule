// 수치 함수: 정규분포 누적확률, 박스-뮬러 정규난수, 삼중대각행렬 풀이.
//
// 출처: 『C++언어를 이용한 파생상품의 이해』 mathlib.h (인쇄 240쪽), 별첨 I 일반 함수 (인쇄 569~573쪽)
// 책과 다르게 바꾼 점 (계산 방법은 같음):
//   - N(z): 책은 다항식 근사(Abramowitz-Stegun, 오차 약 1e-7). 여기서는 std::erfc 로 정확히 계산한다.
//   - 박스-뮬러: 책은 rand() + static 변수 + 시각으로 seed. 여기서는 seed 를 받는 객체로 만들어
//     같은 요청이면 같은 결과가 나오고, 여러 스레드에서 동시에 호출해도 안전하다.
//   - 삼중대각: 책은 n×n 행렬을 매 단계 복사해 소거. 여기서는 세 대각선만 저장해 같은 소거·후진대입을 한다.
#pragma once

#include <cstdint>
#include <random>
#include <vector>

namespace european_option {

// 표준정규분포 누적확률 N(z)
double norm_cdf(double z);

// 박스-뮬러 변환으로 표준정규난수 생성 (한 번에 두 개를 만들고 하나는 다음 호출에 사용)
class BoxMuller {
public:
    explicit BoxMuller(std::uint64_t seed) : rng_(seed) {}
    double next();

private:
    std::mt19937_64 rng_;
    std::uniform_real_distribution<double> uniform_{0.0, 1.0};
    bool has_spare_ = false;
    double spare_ = 0.0;
};

// 삼중대각 연립방정식 풀이:
//   lower[i] * x[i-1] + diag[i] * x[i] + upper[i] * x[i+1] = rhs[i]   (i = 0..n-1, lower[0]·upper[n-1] 은 무시)
// 피벗 없이 전진소거 후 후진대입. 대각원소가 0 이 되면 std::runtime_error.
std::vector<double> solve_tridiagonal(const std::vector<double>& lower, std::vector<double> diag,
                                      const std::vector<double>& upper, std::vector<double> rhs);

}  // namespace european_option
