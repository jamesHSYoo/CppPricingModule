// C 함수 경계에서 C++ 예외를 막는 공통 처리.
//
// 상품 모듈이 공개하는 C 함수(예: european_option_price)는 C++ 예외를 밖으로 던지면 안 된다
// (호출한 Rust·Python 프로세스가 종료됨). 계산 본문을 `guarded` 로 감싸면 예외를 반환 코드와
// 오류 메시지로 바꿔 준다.
//
//   std::invalid_argument → -1 (입력 오류)
//   그 밖의 std::exception → -3 (계산 오류)
//   그 밖의 예외           → -9
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>

namespace cppmodule {

enum ReturnCode : int32_t {
    kOk = 0,
    kBadInput = -1,
    kCalcError = -3,
    kUnknownError = -9,
};

// 오류 메시지 기록. 버퍼가 작으면 잘라서 기록한다. err_buf 가 NULL 이면 아무것도 안 함
inline void write_message(const std::string& msg, char* err_buf, int32_t err_len) {
    if (err_buf == nullptr || err_len <= 0) return;
    const size_t n = std::min(msg.size(), static_cast<size_t>(err_len - 1));
    std::memcpy(err_buf, msg.data(), n);
    err_buf[n] = '\0';
}

template <class Body>
int32_t guarded(char* err_buf, int32_t err_len, Body&& body) noexcept {
    try {
        body();
        write_message("", err_buf, err_len);
        return kOk;
    } catch (const std::invalid_argument& e) {
        write_message(e.what(), err_buf, err_len);
        return kBadInput;
    } catch (const std::exception& e) {
        write_message(e.what(), err_buf, err_len);
        return kCalcError;
    } catch (...) {
        write_message("unknown C++ exception", err_buf, err_len);
        return kUnknownError;
    }
}

}  // namespace cppmodule
