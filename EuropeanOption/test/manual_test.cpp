// 직접 값을 넣어 EuropeanOption.so 를 계산해 보는 프로그램.
// .so 를 Rust·Python 과 같은 방식(dlopen + european_option_price)으로 불러 평가 방법별 가격을 표로 보여준다.
//
// 실행 (EuropeanOption 폴더에서):
//   make run                                   값을 하나씩 물어봄 (Enter = 기본값)
//   make run ARGS="spot=105 strike=100"        지정한 값만 바꾸고 바로 계산
//   make run ARGS="type=put method=trinomial n_step=1000"
//
// 입력 이름 (기본값 = 책 『C++언어를 이용한 파생상품의 이해』 15.1 main.cpp 예제)
//   type      call | put                       call
//   spot      기초자산 가격                    100
//   strike    행사가격                         110
//   maturity  잔존만기 (년)                    1
//   rate      무위험이자율 (0.05 = 5%)         0.05
//   dividend  배당률 (0.01 = 1%)               0.01
//   vol       변동성 (0.3 = 30%)               0.3
//   method    all | analytic | monte_carlo | binomial | lognormal_binomial | trinomial | implicit_fdm    all
//   n_step    트리·FDM 시간 단계 수            200
//   n_sim     시뮬레이션 횟수                  30000
//   n_spot    FDM 주가 격자 수                 400
//   seed      시뮬레이션 난수 seed             1
#include <dlfcn.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "european_option_api.h"

using PriceFn = decltype(&european_option_price);

namespace {

struct Field {
    const char* key;
    const char* label;
    std::string value;  // 기본값 → 입력값
    bool numeric;
};

// 입력 순서 = 물어보는 순서
std::vector<Field> default_fields() {
    return {
        {"type", "옵션 종류 (call/put)", "call", false},
        {"spot", "기초자산 가격", "100", true},
        {"strike", "행사가격", "110", true},
        {"maturity", "잔존만기 (년)", "1", true},
        {"rate", "무위험이자율 (0.05 = 5%)", "0.05", true},
        {"dividend", "배당률 (0.01 = 1%)", "0.01", true},
        {"vol", "변동성 (0.3 = 30%)", "0.3", true},
        {"method", "평가 방법 (all 또는 방법 이름)", "all", false},
        {"n_step", "트리·FDM 시간 단계 수", "200", true},
        {"n_sim", "시뮬레이션 횟수", "30000", true},
        {"n_spot", "FDM 주가 격자 수", "400", true},
        {"seed", "시뮬레이션 seed", "1", true},
    };
}

const char* kMethods[] = {"analytic", "monte_carlo", "binomial", "lognormal_binomial", "trinomial", "implicit_fdm"};

Field* find_field(std::vector<Field>& fields, const std::string& key) {
    for (Field& f : fields) {
        if (key == f.key) return &f;
    }
    return nullptr;
}

bool is_number(const std::string& s) {
    if (s.empty()) return false;
    char* end = nullptr;
    std::strtod(s.c_str(), &end);
    return end != nullptr && *end == '\0';
}

// 화면 폭에 맞춰 오른쪽을 공백으로 채운다 (한글 등 3바이트 UTF-8 문자는 2칸)
std::string pad(const std::string& s, size_t width) {
    size_t w = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const size_t len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : 4;
        w += len >= 3 ? 2 : 1;
        i += len;
    }
    return w >= width ? s : s + std::string(width - w, ' ');
}

// 값을 하나씩 물어본다. Enter 만 누르면 기본값 유지
void ask(std::vector<Field>& fields) {
    std::printf("값을 입력하세요. Enter 만 누르면 [기본값] 을 씁니다.\n\n");
    for (Field& f : fields) {
        while (true) {
            std::printf("  %s [%s] : ", pad(f.label, 32).c_str(), f.value.c_str());
            std::fflush(stdout);
            std::string line;
            if (!std::getline(std::cin, line)) return;  // 입력 끝 (Ctrl+D) → 나머지는 기본값
            const auto b = line.find_first_not_of(" \t");
            const auto e = line.find_last_not_of(" \t\r");
            line = (b == std::string::npos) ? "" : line.substr(b, e - b + 1);
            if (line.empty()) break;
            if (f.numeric && !is_number(line)) {
                std::printf("    숫자를 입력하세요.\n");
                continue;
            }
            f.value = line;
            break;
        }
    }
    std::printf("\n");
}

struct Result {
    int32_t rc;
    double price;
    std::string err;
    double ms;
};

// 입력값(문자열)을 함수 인자로 바꿔 호출
Result call(PriceFn f, const std::vector<Field>& fields, int32_t method) {
    std::map<std::string, std::string> v;
    for (const Field& fd : fields) v[fd.key] = fd.value;
    int32_t type = v["type"] == "call" ? EO_CALL : v["type"] == "put" ? EO_PUT : 0;  // 0 → 모듈이 입력 오류로 응답
    Result r{0, NAN, "", 0};
    char err[256] = "";
    const auto t0 = std::chrono::steady_clock::now();
    r.rc = f(type, std::stod(v["spot"]), std::stod(v["strike"]), std::stod(v["maturity"]), std::stod(v["rate"]),
             std::stod(v["dividend"]), std::stod(v["vol"]), method, static_cast<int32_t>(std::stod(v["n_step"])),
             static_cast<int64_t>(std::stod(v["n_sim"])), static_cast<int32_t>(std::stod(v["n_spot"])),
             static_cast<uint64_t>(std::stod(v["seed"])), &r.price, err, sizeof err);
    r.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    r.err = err;
    return r;
}

// 방법별로 실제 쓰인 인자 표시
std::string used_args(const std::vector<Field>& fields, int32_t method) {
    std::map<std::string, std::string> v;
    for (const Field& fd : fields) v[fd.key] = fd.value;
    switch (method) {
        case EO_METHOD_MONTE_CARLO:
            return "n_sim=" + v["n_sim"] + ", seed=" + v["seed"];
        case EO_METHOD_BINOMIAL:
        case EO_METHOD_LOGNORMAL_BINOMIAL:
        case EO_METHOD_TRINOMIAL:
            return "n_step=" + v["n_step"];
        case EO_METHOD_IMPLICIT_FDM: {
            long n_spot = static_cast<long>(std::stod(v["n_spot"]));
            if (n_spot % 2 == 0) ++n_spot;  // 책 규칙: 짝수면 +1
            return "n_step=" + v["n_step"] + ", n_spot=" + std::to_string(n_spot);
        }
        default:
            return "";
    }
}

void usage(const char* prog) {
    std::printf(
        "사용법: %s <EuropeanOption.so> [이름=값 ...]\n"
        "  이름=값 이 없으면 값을 하나씩 물어봅니다.\n"
        "  이름: type spot strike maturity rate dividend vol method n_step n_sim n_spot seed\n"
        "  예  : %s build/EuropeanOption.so spot=105 strike=100 method=trinomial n_step=1000\n",
        prog, prog);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 2;
    }
    void* lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        std::printf("dlopen 실패: %s\n", dlerror());
        return 1;
    }
    auto f = reinterpret_cast<PriceFn>(dlsym(lib, "european_option_price"));
    if (!f) {
        std::printf("european_option_price 가 없습니다: %s\n", dlerror());
        return 1;
    }

    std::vector<Field> fields = default_fields();
    if (argc == 2) {
        ask(fields);
    } else {
        for (int i = 2; i < argc; ++i) {
            const std::string arg = argv[i];
            const auto eq = arg.find('=');
            Field* field = (eq == std::string::npos) ? nullptr : find_field(fields, arg.substr(0, eq));
            if (!field) {
                std::printf("알 수 없는 인자: %s\n\n", arg.c_str());
                usage(argv[0]);
                return 2;
            }
            const std::string value = arg.substr(eq + 1);
            if (field->numeric && !is_number(value)) {
                std::printf("%s 는 숫자여야 합니다: %s\n", field->key, value.c_str());
                return 2;
            }
            field->value = value;
        }
    }

    std::printf("입력값\n");
    for (const Field& fd : fields) std::printf("  %-9s = %s\n", fd.key, fd.value.c_str());
    std::printf("\n");

    const std::string selected = find_field(fields, "method")->value;
    std::vector<int32_t> methods;
    for (int32_t m = 0; m < 6; ++m) {
        if (selected == "all" || selected == kMethods[m]) methods.push_back(m);
    }
    if (methods.empty()) {
        std::printf("알 수 없는 method: %s (all, analytic, monte_carlo, binomial, lognormal_binomial, trinomial, "
                    "implicit_fdm)\n",
                    selected.c_str());
        return 2;
    }

    // 비교 기준: 해석해 (실패하면 비교 열을 비움)
    const Result base = call(f, fields, EO_METHOD_ANALYTIC);
    const double analytic = base.rc == EO_OK ? base.price : NAN;

    // 한글은 화면에서 2칸이라 printf 폭 대신 직접 맞춘다 (열 폭: 20, 16, 14, 10)
    std::printf("%-20s %16s %s %s  %s\n", "method", "price", " 해석해와 차이", "  시간(ms)", "사용 인자");
    std::printf("%s\n", std::string(90, '-').c_str());
    int failed = 0;
    for (int32_t m : methods) {
        const Result r = call(f, fields, m);
        if (r.rc != EO_OK) {
            ++failed;
            std::printf("%-20s 오류 (코드 %d): %s\n", kMethods[m], r.rc, r.err.c_str());
            continue;
        }
        char diff[32] = "";
        if (!std::isnan(analytic)) std::snprintf(diff, sizeof diff, "%+.6f", r.price - analytic);
        std::printf("%-20s %16.6f %14s %10.3f  %s\n", kMethods[m], r.price, diff, r.ms,
                    used_args(fields, m).c_str());
    }
    std::printf("\n오류 코드: -1 입력 오류, -3 계산 오류, -9 알 수 없는 오류\n");

    dlclose(lib);
    return failed ? 1 : 0;
}
