// 유럽형 옵션 Black-Scholes-Merton 평가 (연속 배당수익률 포함).
#pragma once

namespace european_option {

enum class OptionType { Call, Put };

struct Params {
    OptionType type;
    double spot;        // 기초자산 가격
    double strike;      // 행사가
    double maturity;    // 만기 (년)
    double rate;        // 무위험이자율 (연속복리)
    double dividend;    // 배당수익률 (연속복리)
    double volatility;  // 변동성 (연율)
};

// 단위: theta 는 연 단위(1년 경과당), vega / rho 는 1.0(=100%p) 변화당.
// Rust 내장 reference 엔진(RustValuationProgram4SecuritiesCompany/src/engine/reference.rs)과 같은 규약 → 교차검증 가능.
struct Result {
    double price;
    double delta;
    double gamma;
    double vega;
    double theta;
    double rho;
};

// 입력 오류 시 std::invalid_argument
Result price(const Params& p);

}  // namespace european_option
