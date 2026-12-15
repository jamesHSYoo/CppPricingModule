// 평가 입력 자료: 기초자산(Index), 금리(Yield), 상품(Product).
//
// 출처: 『C++언어를 이용한 파생상품의 이해』 15.1 유로피언옵션, index.h / yield.h / product.h (인쇄 241~244쪽)
// 책의 CIndex / CYield / CProduct 클래스와 같은 구성. 서버에서 호출되므로 cin 입력 함수(get_spot 등)는 두지 않고,
// 값은 요청 JSON 에서 채운다 (c_api.cpp). 단위도 책의 내부 값과 같다 (비율, 0.05 = 5%).
#pragma once

namespace european_option {

// CIndex: 기초자산
struct Index {
    double spot;      // 기초자산 가격
    double vol;       // 변동성 (연율)
    double dividend;  // 배당률 (연속복리)
};

// CYield: 금리
struct Yield {
    double riskfree;  // 무위험이자율 (연속복리)
};

enum class OptionType { Call, Put };

// CProduct: 상품
struct Product {
    OptionType type;
    double strike;    // 행사가격
    double maturity;  // 잔존만기 (년)
};

// 책의 iop: call = 1, put = -1 → payoff = max(iop * (S - X), 0)
inline int option_sign(OptionType t) { return t == OptionType::Call ? 1 : -1; }

}  // namespace european_option
