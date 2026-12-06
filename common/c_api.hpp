// Rust 서버(RustValuationProgram4SecuritiesCompany/src/engine/cpp_dll.rs)와 맞춘 C ABI 규약 공통 처리.
//
//   int price_json(const char* request_json, char* out_buf, int out_len);
//
//   입력 : UTF-8 JSON {"product": "...", "params": {...}}
//   출력 : out_buf 에 UTF-8 JSON 을 NUL 종료로 기록
//   반환 : 0 = 성공
//          음수 = 실패 (out_buf 에 오류 메시지)  -1 입력 오류, -2 없는 상품, -3 계산 오류, -9 알 수 없는 오류
//          양수 = 버퍼 부족 (필요한 바이트 수, NUL 포함) → 서버가 버퍼를 키워 다시 호출
//
// 상품 모듈은 `run_price_json` 에 계산 함수만 넘기면 된다. C++ 예외는 여기서 모두 잡아
// C 경계 밖으로 나가지 않게 한다 (예외가 경계를 넘으면 프로세스가 종료됨).
#pragma once

#include <algorithm>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>

#include "json.hpp"

#if defined(_WIN32)
#define CPPMODULE_EXPORT extern "C" __declspec(dllexport)
#else
#define CPPMODULE_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace cppmodule {

enum ReturnCode : int {
    kOk = 0,
    kBadRequest = -1,
    kUnknownProduct = -2,
    kCalcError = -3,
    kUnknownError = -9,
};

// 요청한 상품이 이 모듈에서 지원하지 않는 경우
struct UnknownProduct : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// 계산 중 오류 (수치 실패 등). 입력 오류는 std::invalid_argument 를 던진다.
struct CalcError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// 성공 결과 기록. 버퍼가 작으면 필요한 크기를 돌려준다.
inline int write_result(const std::string& body, char* out, int out_len) {
    const size_t need = body.size() + 1;
    if (out == nullptr || out_len < 0 || need > static_cast<size_t>(out_len)) return static_cast<int>(need);
    std::memcpy(out, body.c_str(), need);
    return kOk;
}

// 오류 메시지 기록. 버퍼가 작으면 잘라서 기록한다 (오류 경로에서는 재시도 없음).
inline int write_error(int code, const std::string& msg, char* out, int out_len) {
    if (out != nullptr && out_len > 0) {
        const size_t n = std::min(msg.size(), static_cast<size_t>(out_len - 1));
        std::memcpy(out, msg.data(), n);
        out[n] = '\0';
    }
    return code;
}

// handler: (const std::string& product, const json::Value& params) -> json::Value
template <class Handler>
int run_price_json(const char* request, char* out, int out_len, Handler&& handler) noexcept {
    try {
        if (request == nullptr) return write_error(kBadRequest, "request is null", out, out_len);
        const json::Value req = json::parse(request);
        if (!req.is_object()) throw std::invalid_argument("request must be a JSON object");
        const std::string& product = req.at("product").as_string("product");
        static const json::Value kEmpty = json::Value::object();
        const json::Value* params = req.find("params");
        if (params == nullptr || params->is_null()) params = &kEmpty;
        if (!params->is_object()) throw std::invalid_argument("params must be a JSON object");

        const json::Value result = handler(product, *params);
        return write_result(result.dump(), out, out_len);
    } catch (const UnknownProduct& e) {
        return write_error(kUnknownProduct, e.what(), out, out_len);
    } catch (const std::invalid_argument& e) {
        return write_error(kBadRequest, e.what(), out, out_len);
    } catch (const std::exception& e) {
        return write_error(kCalcError, e.what(), out, out_len);
    } catch (...) {
        return write_error(kUnknownError, "unknown C++ exception", out, out_len);
    }
}

}  // namespace cppmodule
