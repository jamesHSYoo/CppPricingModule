/*
 * EuropeanOption 공개 C 인터페이스.
 *
 * 인자를 직접 받는 C 함수 하나를 공개한다. C, C++, Rust(FFI), Python(ctypes), Excel VBA 등
 * C 함수를 부를 수 있는 어디서나 같은 방식으로 호출한다.
 *
 * 평가 방법은 『C++언어를 이용한 파생상품의 이해』 15.1 유로피언옵션 (인쇄 239~252쪽)의 CPrice 함수들:
 *   method                    책 함수
 *   EO_METHOD_ANALYTIC        black_scholes_option_price
 *   EO_METHOD_MONTE_CARLO     simulation_european_option_price               (n_sim, seed 사용)
 *   EO_METHOD_BINOMIAL        binomial_tree_european_option_price            (n_step 사용)
 *   EO_METHOD_LOGNORMAL_BINOMIAL lognormal_binomial_tree_european_option_price (n_step 사용)
 *   EO_METHOD_TRINOMIAL       trinomial_tree_european_option_price           (n_step 사용)
 *   EO_METHOD_IMPLICIT_FDM    implicit_fdm_european_option_price             (n_step, n_spot 사용)
 * 사용하지 않는 인자는 무시한다 (범위 검사도 하지 않음).
 *
 * Python 예:
 *   lib = ctypes.CDLL("EuropeanOption.so")
 *   price = ctypes.c_double(); err = ctypes.create_string_buffer(256)
 *   rc = lib.european_option_price(1, 100.0, 110.0, 1.0, 0.05, 0.01, 0.3, 4, 200, 30000, 400, 1,
 *                                  ctypes.byref(price), err, 256)      # 4 = 삼항트리
 *   (argtypes 를 지정한 래퍼: python/european_option.py)
 */
#ifndef EUROPEAN_OPTION_API_H
#define EUROPEAN_OPTION_API_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(EUROPEAN_OPTION_BUILD)
#    define EO_API __declspec(dllexport)
#  else
#    define EO_API __declspec(dllimport)
#  endif
#else
#  define EO_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* option_type (책의 iop) */
#define EO_CALL 1
#define EO_PUT (-1)

/* method */
#define EO_METHOD_ANALYTIC 0
#define EO_METHOD_MONTE_CARLO 1
#define EO_METHOD_BINOMIAL 2
#define EO_METHOD_LOGNORMAL_BINOMIAL 3
#define EO_METHOD_TRINOMIAL 4
#define EO_METHOD_IMPLICIT_FDM 5

/* 책 main.cpp 의 기본값 (호출하는 쪽에서 값을 정하지 않을 때 사용 권장) */
#define EO_DEFAULT_N_STEP 200
#define EO_DEFAULT_N_SIM 30000
#define EO_DEFAULT_N_SPOT 400
#define EO_DEFAULT_SEED 1

/* 허용 범위 (계산 시간 상한) */
#define EO_MAX_N_STEP 20000
#define EO_MAX_N_SIM 50000000
#define EO_MIN_N_SPOT 5
#define EO_MAX_N_SPOT 20001

/* 반환 코드 */
#define EO_OK 0
#define EO_ERR_INPUT (-1)   /* 입력 오류: 음수 가격, 범위 밖 단계 수, 잘못된 option_type/method 등 */
#define EO_ERR_CALC (-3)    /* 계산 불가: 트리 확률이 0~1 밖, 행렬 특이 등 */
#define EO_ERR_UNKNOWN (-9) /* 알 수 없는 오류 */

/*
 * 유로피언옵션 가격.
 *
 *   option_type  EO_CALL(1) 또는 EO_PUT(-1)
 *   spot         기초자산 가격 (> 0)
 *   strike       행사가격 (> 0)
 *   maturity     잔존만기, 년 (> 0)
 *   rate         무위험이자율, 연속복리 (0.05 = 5%)
 *   dividend     배당률, 연속복리 (0.01 = 1%)
 *   volatility   변동성, 연율 (0.3 = 30%, > 0)
 *   method       EO_METHOD_*
 *   n_step       트리·FDM 시간 단계 수 (1 ~ EO_MAX_N_STEP)
 *   n_sim        시뮬레이션 횟수 (1 ~ EO_MAX_N_SIM)
 *   n_spot       FDM 주가 격자 수 (EO_MIN_N_SPOT ~ EO_MAX_N_SPOT). 짝수면 1 을 더해 홀수로 사용 (책과 같음)
 *   seed         시뮬레이션 난수 seed. 같은 seed 면 같은 결과
 *   out_price    [출력] 가격. 성공했을 때만 기록
 *   err_buf      [출력] 실패 시 오류 메시지 (UTF-8, NUL 종료, err_len 바이트로 잘림). NULL 가능
 *   err_len      err_buf 크기 (바이트)
 *
 * 반환: EO_OK 또는 EO_ERR_*. 스레드 안전 (전역 상태 없음).
 */
EO_API int32_t european_option_price(int32_t option_type, double spot, double strike, double maturity, double rate,
                                     double dividend, double volatility, int32_t method, int32_t n_step,
                                     int64_t n_sim, int32_t n_spot, uint64_t seed, double* out_price, char* err_buf,
                                     int32_t err_len);

#ifdef __cplusplus
}
#endif

#endif /* EUROPEAN_OPTION_API_H */
