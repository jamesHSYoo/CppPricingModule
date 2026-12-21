// EuropeanOptionPricer 유닛테스트
//
// VS Code: 이 파일을 연 상태에서 "C/C++ 파일 디버그" 실행.
//          EuropeanOption.cpp 안에 찍은 중단점에서도 멈춘다.
// 터미널 (test 폴더에서):
//   clang++ -std=c++17 -g -O0 test_EuropeanOption.cpp -o test_EuropeanOption && ./test_EuropeanOption

#include <cmath>
#include <iostream>
#include <vector>

// .cpp 를 직접 포함하므로 이 파일 하나만 컴파일하면 된다. (EuropeanOption.cpp 를 함께 컴파일하면 중복 정의 에러)
#include "../EuropeanOption.cpp"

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
