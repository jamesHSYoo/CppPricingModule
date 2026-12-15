// 유로피언옵션 평가 방법 6가지.
//
// 출처: 『C++언어를 이용한 파생상품의 이해』 15.1 유로피언옵션, price.h / price.cpp (인쇄 244~251쪽)
// 책의 CPrice 멤버 함수와 1:1 대응 (결과를 m_price 에 저장하는 대신 반환값으로 돌려준다).
//
//   black_scholes_price            ← black_scholes_option_price
//   simulation_price               ← simulation_european_option_price
//   binomial_tree_price            ← binomial_tree_european_option_price
//   lognormal_binomial_tree_price  ← lognormal_binomial_tree_european_option_price
//   trinomial_tree_price           ← trinomial_tree_european_option_price
//   implicit_fdm_price             ← implicit_fdm_european_option_price
//
// 입력 오류는 std::invalid_argument, 계산 불가(트리 확률이 0~1 밖 등)는 std::runtime_error.
#pragma once

#include <cstdint>

#include "market.hpp"

namespace european_option {

// 입력값 검사: spot, strike, maturity, vol > 0, 모든 값 유한
void validate(const Index& index, const Yield& yield, const Product& product);

// 블랙-숄즈 해석해 (배당 포함)
double black_scholes_price(const Index& index, const Yield& yield, const Product& product);

// 몬테카를로 시뮬레이션: 만기 주가를 박스-뮬러 정규난수로 n_sim 개 생성, payoff 평균을 현가
double simulation_price(const Index& index, const Yield& yield, const Product& product, long n_sim,
                        std::uint64_t seed);

// 이항트리 (up = e^{σ√dt}, down = 1/up)
double binomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step);

// 로그정규분포를 적용한 이항트리 (로그주가 간격 dx = √(σ²dt + ν²dt²))
double lognormal_binomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step);

// 삼항트리 (dx = σ√(3dt))
double trinomial_tree_price(const Index& index, const Yield& yield, const Product& product, int n_step);

// 암묵적 유한차분법. n_spot 이 짝수면 책처럼 1 을 더해 홀수로 만든다 (평가 주가를 격자 가운데에 둠).
// used_n_spot 이 nullptr 이 아니면 실제 사용한 격자 수를 기록한다.
double implicit_fdm_price(const Index& index, const Yield& yield, const Product& product, int n_step, int n_spot,
                          int* used_n_spot = nullptr);

}  // namespace european_option
