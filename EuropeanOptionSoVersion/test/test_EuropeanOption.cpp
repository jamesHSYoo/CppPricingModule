// EuropeanOptionPricer 유닛테스트
//
// VS Code: 왼쪽 "실행 및 디버그"에서 "EuropeanOption 테스트 디버그"를 고르고 F5.
//          EuropeanOption.cpp 와 상위 폴더의 다른 .cpp 안에 찍은 중단점에서도 멈춘다.
// 터미널 (test 폴더에서, Mac):
//   clang++ -std=c++17 -g -O0 test_EuropeanOption.cpp ../*.cpp -o test_EuropeanOption && ./test_EuropeanOption

#include <cmath>
#include <iostream>
#include <vector>

// 선언만 가져온다. 구현은 빌드할 때 ../*.cpp 로 함께 컴파일된다.
#include "../EuropeanOption.h"

static int g_failed = 0;

static void check(bool ok, const char *name)
{
    std::cout << (ok ? "[성공] " : "[실패] ") << name << std::endl;
    if (!ok) g_failed++;
}

// 기대값과 비교할 때 사용: |actual - expected| <= tolerance 이면 성공
[[maybe_unused]] static void check_near(double actual, double expected, double tolerance, const char *name)
{
    bool ok = std::fabs(actual - expected) <= tolerance;
    check(ok, name);
    if (!ok) std::cout << "       결과: " << actual << ", 기대값: " << expected << std::endl;
}

// 테스트 입력값 (필요에 맞게 수정)
static const int VALUATION_DATE = 20261221;
static const std::vector<double> TENORS = {0.25, 0.5, 1.0, 2.0, 3.0};
static const std::vector<double> RATES = {0.030, 0.031, 0.032, 0.034, 0.035};

static double run_pricer(std::vector<double> &tenors, std::vector<double> &rates)
{
    return EuropeanOptionPricer(VALUATION_DATE, tenors.data(), rates.data(), (int)rates.size());
}

// 결과가 NaN 이나 무한대가 아닌 정상적인 숫자인지
static void test_result_is_finite()
{
    std::vector<double> tenors = TENORS, rates = RATES;
    double price = run_pricer(tenors, rates);
    std::cout << "       가격: " << price << std::endl;
    check(std::isfinite(price), "결과가 유한한 숫자");
}

// 함수가 입력 배열을 바꾸지 않는지
static void test_inputs_are_not_modified()
{
    std::vector<double> tenors = TENORS, rates = RATES;
    run_pricer(tenors, rates);
    check(tenors == TENORS && rates == RATES, "입력 배열이 바뀌지 않음");
}

// 정답을 아는 값과 비교: 로직을 작성한 뒤 기대값을 넣고, main 에서도 주석을 푼다.
// static void test_known_price()
// {
//     std::vector<double> tenors = TENORS, rates = RATES;
//     check_near(run_pricer(tenors, rates), 기대값, 1e-4, "알고 있는 가격과 일치");
// }

int main()
{
    test_result_is_finite();
    test_inputs_are_not_modified();
    // test_known_price();

    std::cout << (g_failed == 0 ? "모든 테스트 성공" : "실패한 테스트 있음") << " (실패 " << g_failed << "개)" << std::endl;
    return g_failed == 0 ? 0 : 1;
}
