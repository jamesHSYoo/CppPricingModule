// 빌드된 .so 를 Rust·Python 과 같은 방식(dlopen + european_option_price)으로 불러 검증한다.
//   사용: test_EuropeanOption <EuropeanOption.so 경로>
//
// 기준값 출처: 『C++언어를 이용한 파생상품의 이해』 [그림 15-1] 각 평가 방법들에 의한 유로피언콜옵션 평가 결과 (인쇄 252쪽)
//   S=100, X=110, r=0.05, q=0.01, σ=0.3, T=1, n_step=200, n_sim=30000, n_spot=400
//   해석해 9.52957 / 시뮬레이션 9.62576 / Binomial 9.53539 / 로그정규 Binomial 9.53527 / Trinomial 9.53623 / Implicit FDM 9.52378
#include <dlfcn.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "european_option_api.h"

using PriceFn = decltype(&european_option_price);

static int g_failed = 0;

#define CHECK(cond, ...)                                    \
    do {                                                    \
        if (!(cond)) {                                      \
            ++g_failed;                                     \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            std::printf(__VA_ARGS__);                       \
            std::printf("\n");                              \
        }                                                   \
    } while (0)

static PriceFn g_f = nullptr;

// 함수 인자 (기본값 = 책 예제)
struct Args {
    int32_t type = EO_CALL;
    double spot = 100, strike = 110, maturity = 1, rate = 0.05, dividend = 0.01, vol = 0.3;
    int32_t method = EO_METHOD_ANALYTIC;
    int32_t n_step = EO_DEFAULT_N_STEP;
    int64_t n_sim = EO_DEFAULT_N_SIM;
    int32_t n_spot = EO_DEFAULT_N_SPOT;
    uint64_t seed = EO_DEFAULT_SEED;
};

struct Result {
    int32_t rc;
    double price;
    std::string err;
};

static Result call(const Args& a, int32_t err_len = 256) {
    Result r{0, NAN, ""};
    char err[256] = "?";
    r.rc = g_f(a.type, a.spot, a.strike, a.maturity, a.rate, a.dividend, a.vol, a.method, a.n_step, a.n_sim, a.n_spot,
               a.seed, &r.price, err, err_len);
    r.err = err;
    return r;
}

static double price_of(const Args& a) {
    Result r = call(a);
    if (r.rc != 0) {
        std::printf("FAIL unexpected rc=%d %s (method %d)\n", r.rc, r.err.c_str(), a.method);
        ++g_failed;
    }
    return r.price;
}

static Args with_method(int32_t method, int32_t n_step = EO_DEFAULT_N_STEP) {
    Args a;
    a.method = method;
    a.n_step = n_step;
    return a;
}

static void book_figure_15_1() {
    struct Case {
        int32_t method;
        const char* name;
        double book;
    };
    // 트리·FDM 은 난수가 없으므로 책 출력(소수 5자리)과 반올림 오차 범위에서 같아야 한다.
    const Case cases[] = {
        {EO_METHOD_BINOMIAL, "binomial", 9.53539},
        {EO_METHOD_LOGNORMAL_BINOMIAL, "lognormal_binomial", 9.53527},
        {EO_METHOD_TRINOMIAL, "trinomial", 9.53623},
        {EO_METHOD_IMPLICIT_FDM, "implicit_fdm", 9.52378},
    };
    for (const Case& c : cases) {
        double p = price_of(with_method(c.method));
        CHECK(std::fabs(p - c.book) < 5e-6, "%s: %.8f vs book %.5f", c.name, p, c.book);
        std::printf("  %-20s %.6f (책 %.5f)\n", c.name, p, c.book);
    }

    // 해석해: 책은 N() 을 다항식 근사(오차 ~1e-7)로 계산해 9.52957. 이 모듈은 erfc 로 정확히 계산 → 9.5295839
    double analytic = price_of(Args{});
    CHECK(std::fabs(analytic - 9.5295839182) < 1e-9, "analytic %.10f", analytic);
    CHECK(std::fabs(analytic - 9.52957) < 2e-5, "analytic vs book %.10f", analytic);
    std::printf("  %-20s %.6f (책 9.52957, 책은 N() 근사식 사용)\n", "analytic", analytic);

    // 시뮬레이션: 책 값(9.62576)은 실행마다 다른 난수 결과. 해석해와 통계적 오차 범위에서 비교
    double mc = price_of(with_method(EO_METHOD_MONTE_CARLO));
    CHECK(std::fabs(mc - analytic) < 0.4, "monte_carlo(30000) %.6f vs analytic %.6f", mc, analytic);
    std::printf("  %-20s %.6f (책 9.62576, 난수에 따라 다름)\n", "monte_carlo", mc);
}

static void methods_converge_to_analytic() {
    // 책 예제 외 조건: 풋, ITM, 배당 큰 경우. 단계를 늘리면 해석해에 수렴해야 한다.
    struct Input {
        int32_t type;
        double s, k, q;
    };
    const Input inputs[] = {{EO_PUT, 100, 110, 0.01}, {EO_CALL, 120, 100, 0.04}, {EO_PUT, 90, 80, 0.0}};
    for (const Input& in : inputs) {
        Args a;
        a.type = in.type;
        a.spot = in.s;
        a.strike = in.k;
        a.dividend = in.q;
        const double exact = price_of(a);
        for (int32_t m : {EO_METHOD_BINOMIAL, EO_METHOD_LOGNORMAL_BINOMIAL, EO_METHOD_TRINOMIAL, EO_METHOD_IMPLICIT_FDM}) {
            Args b = a;
            b.method = m;
            b.n_step = (m == EO_METHOD_IMPLICIT_FDM) ? 1000 : 2000;
            b.n_spot = 1001;
            double p = price_of(b);
            CHECK(std::fabs(p - exact) < 5e-3, "type %d method %d S=%g K=%g: %.6f vs exact %.6f", in.type, m, in.s,
                  in.k, p, exact);
        }
        Args c = a;
        c.method = EO_METHOD_MONTE_CARLO;
        c.n_sim = 2000000;
        double mc = price_of(c);
        CHECK(std::fabs(mc - exact) < 0.05, "type %d mc S=%g K=%g: %.6f vs exact %.6f", in.type, in.s, in.k, mc, exact);
    }

    // 풋-콜 패리티 (해석해): C - P = S e^{-qT} - K e^{-rT}
    Args put;
    put.type = EO_PUT;
    double c = price_of(Args{});
    double p = price_of(put);
    double parity = 100 * std::exp(-0.01) - 110 * std::exp(-0.05);
    CHECK(std::fabs(c - p - parity) < 1e-10, "parity diff %.3e", c - p - parity);
}

static void monte_carlo_seed() {
    Args a = with_method(EO_METHOD_MONTE_CARLO);
    a.seed = 7;
    Args b = a;
    b.seed = 8;
    double x = price_of(a), y = price_of(a), z = price_of(b);
    CHECK(x == y, "same seed must give same price: %.10f %.10f", x, y);
    CHECK(x != z, "different seed should differ: %.10f", x);
}

static void even_n_spot_becomes_odd() {
    // 책 규칙: 짝수 n_spot 은 1 을 더해 사용 → 400 과 401 은 같은 결과
    Args a = with_method(EO_METHOD_IMPLICIT_FDM);
    Args b = a;
    b.n_spot = 401;
    CHECK(price_of(a) == price_of(b), "n_spot 400 and 401 must match");
}

static void unused_args_ignored() {
    // 해석해는 n_step 등을 쓰지 않으므로 범위 밖 값이어도 계산된다
    Args a;
    a.n_step = 0;
    a.n_sim = 0;
    a.n_spot = 0;
    Result r = call(a);
    CHECK(r.rc == EO_OK, "analytic ignores tree args rc=%d %s", r.rc, r.err.c_str());
}

static void errors() {
    auto expect = [](const Args& a, int32_t rc, const char* word) {
        Result r = call(a);
        CHECK(r.rc == rc && r.err.find(word) != std::string::npos, "expected rc=%d '%s', got rc=%d '%s'", rc, word,
              r.rc, r.err.c_str());
        CHECK(std::isnan(r.price), "out_price must be untouched on error");
    };
    Args a;
    a.spot = -1;
    expect(a, EO_ERR_INPUT, "spot");
    a = Args{};
    a.type = 0;
    expect(a, EO_ERR_INPUT, "option_type");
    a = with_method(99);
    expect(a, EO_ERR_INPUT, "method");
    a = with_method(EO_METHOD_BINOMIAL, 0);
    expect(a, EO_ERR_INPUT, "n_step");
    a = with_method(EO_METHOD_IMPLICIT_FDM);
    a.n_spot = 3;
    expect(a, EO_ERR_INPUT, "n_spot");
    a = with_method(EO_METHOD_MONTE_CARLO);
    a.n_sim = int64_t(EO_MAX_N_SIM) + 1;
    expect(a, EO_ERR_INPUT, "n_sim");
    // 트리 확률이 0~1 밖 (단계 수가 너무 적고 금리-배당 차이가 큼) → 계산 오류 -3
    a = with_method(EO_METHOD_BINOMIAL, 1);
    a.strike = 100;
    a.maturity = 10;
    a.rate = 0.5;
    a.dividend = 0;
    a.vol = 0.05;
    expect(a, EO_ERR_CALC, "probability");

    // out_price 가 NULL
    a = Args{};
    char err[128];
    int32_t rc = g_f(a.type, a.spot, a.strike, a.maturity, a.rate, a.dividend, a.vol, a.method, a.n_step, a.n_sim,
                     a.n_spot, a.seed, nullptr, err, sizeof err);
    CHECK(rc == EO_ERR_INPUT, "null out_price rc=%d", rc);

    // 오류 메시지 버퍼: NULL 가능, 작으면 잘림
    double p = 0;
    a.spot = -1;
    rc = g_f(a.type, a.spot, a.strike, a.maturity, a.rate, a.dividend, a.vol, a.method, a.n_step, a.n_sim, a.n_spot,
             a.seed, &p, nullptr, 0);
    CHECK(rc == EO_ERR_INPUT, "null err_buf rc=%d", rc);
    Result small = call(a, 5);
    CHECK(small.rc == EO_ERR_INPUT && small.err.size() == 4, "truncated message '%s'", small.err.c_str());
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: %s <lib.so>\n", argv[0]);
        return 2;
    }
    void* lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        std::printf("dlopen failed: %s\n", dlerror());
        return 1;
    }
    g_f = reinterpret_cast<PriceFn>(dlsym(lib, "european_option_price"));
    if (!g_f) {
        std::printf("european_option_price not exported: %s\n", dlerror());
        return 1;
    }

    std::printf("[그림 15-1] 재현\n");
    book_figure_15_1();
    methods_converge_to_analytic();
    monte_carlo_seed();
    even_n_spot_becomes_odd();
    unused_args_ignored();
    errors();

    dlclose(lib);
    if (g_failed) {
        std::printf("%d check(s) FAILED\n", g_failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
