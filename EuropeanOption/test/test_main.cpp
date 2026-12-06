// 빌드된 .so 를 서버와 같은 방식(dlopen + price_json)으로 불러 검증한다.
//   사용: test_EuropeanOption <libEuropeanOption.so 경로>
#include <dlfcn.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "json.hpp"

using PriceJson = int (*)(const char*, char*, int);
using cppmodule::json::Value;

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

struct Call {
    int rc;
    std::string out;
};

static Call call(PriceJson f, const std::string& req, int buf_len = 4096) {
    std::vector<char> buf(buf_len > 0 ? buf_len : 1);
    int rc = f(req.c_str(), buf.data(), buf_len);
    return {rc, rc <= 0 ? std::string(buf.data()) : std::string()};
}

static std::string request(const char* type, double s, double k, double t, double r, double q, double v) {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  R"({"product":"european_option","params":{"option_type":"%s","spot":%.17g,"strike":%.17g,)"
                  R"("maturity":%.17g,"rate":%.17g,"dividend":%.17g,"volatility":%.17g}})",
                  type, s, k, t, r, q, v);
    return buf;
}

static double price_of(PriceJson f, const std::string& req) {
    Call c = call(f, req);
    if (c.rc != 0) {
        std::printf("unexpected rc=%d %s\n", c.rc, c.out.c_str());
        ++g_failed;
        return NAN;
    }
    return cppmodule::json::parse(c.out).at("price").as_number("price");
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
    auto f = reinterpret_cast<PriceJson>(dlsym(lib, "price_json"));
    if (!f) {
        std::printf("price_json not exported: %s\n", dlerror());
        return 1;
    }

    // 1) 교과서 기준값: S=K=100, T=1, r=5%, σ=20% → Call 10.450583572, Put 5.573526022
    {
        Call c = call(f, request("call", 100, 100, 1, 0.05, 0, 0.2));
        CHECK(c.rc == 0, "rc=%d %s", c.rc, c.out.c_str());
        Value v = cppmodule::json::parse(c.out);
        double price = v.at("price").as_number("price");
        const Value& g = v.at("greeks");
        CHECK(std::fabs(price - 10.450583572185565) < 1e-9, "call price %.12f", price);
        CHECK(std::fabs(g.at("delta").as_number("delta") - 0.6368306511756191) < 1e-9, "delta");
        CHECK(std::fabs(g.at("gamma").as_number("gamma") - 0.018762017345846895) < 1e-9, "gamma");
        CHECK(std::fabs(g.at("vega").as_number("vega") - 37.52403469169379) < 1e-8, "vega");
        std::printf("call ATM: %s\n", c.out.c_str());

        double put = price_of(f, request("put", 100, 100, 1, 0.05, 0, 0.2));
        CHECK(std::fabs(put - 5.573526022256971) < 1e-9, "put price %.12f", put);
    }

    // 2) 풋-콜 패리티 (배당 포함): C - P = S e^{-qT} - K e^{-rT}
    {
        double s = 105, k = 95, t = 0.75, r = 0.03, q = 0.02, v = 0.35;
        double c = price_of(f, request("call", s, k, t, r, q, v));
        double p = price_of(f, request("put", s, k, t, r, q, v));
        double parity = s * std::exp(-q * t) - k * std::exp(-r * t);
        CHECK(std::fabs(c - p - parity) < 1e-10, "parity diff %.3e", c - p - parity);
    }

    // 3) 그릭스 vs 유한차분
    {
        auto px = [&](double s, double t, double r, double v) { return price_of(f, request("call", s, 100, t, r, 0.01, v)); };
        double s = 100, t = 1, r = 0.05, v = 0.2, h = 1e-4;
        Value g = cppmodule::json::parse(call(f, request("call", s, 100, t, r, 0.01, v)).out).at("greeks");
        double fd_delta = (px(s + h, t, r, v) - px(s - h, t, r, v)) / (2 * h);
        double fd_vega = (px(s, t, r, v + h) - px(s, t, r, v - h)) / (2 * h);
        double fd_rho = (px(s, t, r + h, v) - px(s, t, r - h, v)) / (2 * h);
        double fd_theta = -(px(s, t + h, r, v) - px(s, t - h, r, v)) / (2 * h);
        CHECK(std::fabs(g.at("delta").as_number("delta") - fd_delta) < 1e-6, "delta vs fd");
        CHECK(std::fabs(g.at("vega").as_number("vega") - fd_vega) < 1e-5, "vega vs fd");
        CHECK(std::fabs(g.at("rho").as_number("rho") - fd_rho) < 1e-5, "rho vs fd");
        CHECK(std::fabs(g.at("theta").as_number("theta") - fd_theta) < 1e-5, "theta vs fd");
    }

    // 4) dividend 생략 시 0
    {
        double a = price_of(f, R"({"product":"european_option","params":{"option_type":"call","spot":100,"strike":100,"maturity":1,"rate":0.05,"volatility":0.2}})");
        CHECK(std::fabs(a - 10.450583572185565) < 1e-9, "dividend default");
    }

    // 5) 버퍼 부족 → 필요한 바이트 수(양수) 반환, 큰 버퍼로 재호출 시 성공
    {
        std::string req = request("call", 100, 100, 1, 0.05, 0, 0.2);
        Call small = call(f, req, 8);
        CHECK(small.rc > 8, "small buffer rc=%d", small.rc);
        Call again = call(f, req, small.rc);
        CHECK(again.rc == 0 && (int)again.out.size() + 1 == small.rc, "retry rc=%d", again.rc);
    }

    // 6) 오류 처리: 음수 반환 + 메시지
    {
        Call c = call(f, R"({"product":"barrier_option","params":{}})");
        CHECK(c.rc == -2 && c.out.find("barrier_option") != std::string::npos, "unknown product rc=%d %s", c.rc, c.out.c_str());
        c = call(f, request("call", -1, 100, 1, 0.05, 0, 0.2));
        CHECK(c.rc == -1 && c.out.find("spot") != std::string::npos, "negative spot rc=%d %s", c.rc, c.out.c_str());
        c = call(f, R"({"product":"european_option","params":{"option_type":"call","spot":100}})");
        CHECK(c.rc == -1 && c.out.find("missing field") != std::string::npos, "missing rc=%d %s", c.rc, c.out.c_str());
        c = call(f, R"({"product":"european_option","params":{"option_type":"digital","spot":1,"strike":1,"maturity":1,"rate":0,"volatility":0.1}})");
        CHECK(c.rc == -1, "bad type rc=%d %s", c.rc, c.out.c_str());
        c = call(f, "{not json");
        CHECK(c.rc == -1 && c.out.find("invalid JSON") != std::string::npos, "bad json rc=%d %s", c.rc, c.out.c_str());
        c = call(f, R"({"product":"european_option","params":{"option_type":"call","spot":"100"}})");
        CHECK(c.rc == -1, "string number rc=%d %s", c.rc, c.out.c_str());
        std::printf("error sample: %s\n", c.out.c_str());
    }

    dlclose(lib);
    if (g_failed) {
        std::printf("%d check(s) FAILED\n", g_failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
