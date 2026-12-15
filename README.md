# CppPricingModule

금융상품별 C++ 평가 모듈. 상품마다 폴더 하나, 빌드 결과는 `{상품명}.so` 하나.
각 `.so` 는 **인자를 직접 받는 C 함수**를 공개한다 (예: `european_option_price(option_type, spot, strike, ...)`).
C 함수이므로 어느 언어에서나 같은 방식으로 부른다.

- Rust: [RustValuationProgram4SecuritiesCompany](https://github.com/jamesHSYoo/RustValuationProgram4SecuritiesCompany) 서버가
  `CppModule/{상품명}/{상품명}.so` 를 로드하고, 상품별 어댑터(`src/engine/cpp_products/`)가 함수를 호출
- Python: 표준 라이브러리 `ctypes` 로 호출 (`{상품명}/python/` 의 래퍼)
- C/C++: 공개 헤더(`{상품}_api.h`)를 include 하고 링크 또는 dlopen

## 빌드

```bash
make            # 모든 상품 .so 빌드 → {상품명}/build/{상품명}.so
make test       # .so 를 dlopen 해서 공개 C 함수를 자동 검증 (책 결과값 비교 포함)
make install    # ../RustValuationProgram4SecuritiesCompany/CppModule/{상품명}/{상품명}.so 로 복사
```

- 상품 하나만: `make -C EuropeanOption`
- 직접 값을 넣어 계산 (상품 폴더에서): `make run` → 값을 하나씩 물어봄 (Enter = 기본값),
  `make run ARGS="spot=105 strike=100 method=trinomial n_step=1000"` → 지정한 값만 바꿔 바로 계산
- 디버그 빌드: `make DEBUG=1`
- 복사 위치 변경: `make install INSTALL_DIR=/path/to/CppModule`
- macOS·Linux 용 Makefile. Windows `.dll` 빌드 스크립트는 아직 없음

## 구성

```
common.mk                  공통 빌드 규칙
common/c_guard.hpp         C 함수 경계에서 C++ 예외를 반환 코드·오류 메시지로 바꿈 (모든 상품 공용)
EuropeanOption/            유로피언옵션 — 『C++언어를 이용한 파생상품의 이해』 15.1 의 평가 방법 6가지
  european_option_api.h      공개 C 헤더: european_option_price 선언, 상수(EO_CALL, EO_METHOD_* 등)
  c_api.cpp                  european_option_price 구현: 인자 → 책 구조체 → CPrice 함수 선택
  market.hpp                 CIndex / CYield / CProduct (기초자산, 금리, 상품)
  mathlib.hpp/.cpp           정규분포 N(), 박스-뮬러 난수, 삼중대각 풀이 (책 별첨 I)
  price.hpp/.cpp             CPrice: 해석해, 몬테카를로, 이항·로그정규 이항·삼항트리, 암묵적 FDM
  python/european_option.py  Python ctypes 래퍼
  test/test_main.cpp         make test: 자동 검사 (책 [그림 15-1] 값 비교)
  test/manual_test.cpp       make run : 직접 값을 넣어 방법별 가격·해석해와 차이·계산 시간 표시
```

호출 흐름: `european_option_price` (c_api.cpp) → `price.cpp` 의 평가 함수 → `mathlib.cpp`.
`.so` 밖으로 공개되는 심볼은 `european_option_price` 하나뿐 (`-fvisibility=hidden`).

## 공통 규약

- 공개 함수는 `extern "C"`, 고정 크기 타입(`int32_t`, `int64_t`, `uint64_t`, `double`)만 쓴다
- 결과는 마지막 쪽의 출력 포인터로 돌려준다 (`double* out_price`)
- 실패 시 오류 메시지는 호출자가 준 버퍼(`char* err_buf, int32_t err_len`)에 쓴다. 작으면 잘림, NULL 가능
- 반환 코드:

| 반환 | 의미 | Rust 서버 응답 |
|---|---|---|
| 0 | 성공 | 200 |
| -1 | 입력 오류 (음수 가격, 범위 밖 단계 수 등) | 400 |
| -3 | 계산 불가 (트리 확률이 0~1 밖 등) | 502 |
| -9 | 알 수 없는 오류 | 502 |

- 스레드 안전 (전역 상태 없음)

## EuropeanOption

```c
int32_t european_option_price(int32_t option_type,   // EO_CALL(1) / EO_PUT(-1)
                              double spot, double strike, double maturity,
                              double rate, double dividend, double volatility,
                              int32_t method,        // EO_METHOD_* (0~5)
                              int32_t n_step, int64_t n_sim, int32_t n_spot, uint64_t seed,
                              double* out_price, char* err_buf, int32_t err_len);
```

| method | 번호 | 책 함수 | 쓰는 인자 (기본값 = 책 main.cpp) |
|---|---|---|---|
| `analytic` | 0 | `black_scholes_option_price` | - |
| `monte_carlo` | 1 | `simulation_european_option_price` | `n_sim` 30000, `seed` 1 |
| `binomial` | 2 | `binomial_tree_european_option_price` | `n_step` 200 |
| `lognormal_binomial` | 3 | `lognormal_binomial_tree_european_option_price` | `n_step` 200 |
| `trinomial` | 4 | `trinomial_tree_european_option_price` | `n_step` 200 |
| `implicit_fdm` | 5 | `implicit_fdm_european_option_price` | `n_step` 200, `n_spot` 400 (짝수면 +1) |

쓰지 않는 인자는 무시한다. 그릭스는 계산하지 않음.

### Python 에서 호출

```python
import sys; sys.path.insert(0, "EuropeanOption/python")
from european_option import EuropeanOption

eo = EuropeanOption()   # 기본: EuropeanOption/build/EuropeanOption.so (또는 경로 지정, 환경변수 EUROPEAN_OPTION_LIB)
eo.price("call", spot=100, strike=110, maturity=1, rate=0.05, dividend=0.01,
         volatility=0.3, method="trinomial", n_step=200)     # 9.536233...
```

실패하면 `EuropeanOptionError` (`.code` 에 반환 코드). 책 예제를 방법별로 출력: `python3 EuropeanOption/python/european_option.py`

책 [그림 15-1] 과 비교 (S=100, X=110, r=5%, q=1%, σ=30%, T=1):

| method | 이 모듈 | 책 |
|---|---|---|
| binomial | 9.535392 | 9.53539 |
| lognormal_binomial | 9.535273 | 9.53527 |
| trinomial | 9.536233 | 9.53623 |
| implicit_fdm | 9.523779 | 9.52378 |
| analytic | 9.529584 | 9.52957 (책은 N() 을 다항식 근사로 계산, 이 모듈은 erfc 로 정확히 계산) |
| monte_carlo | 9.618287 (seed 1) | 9.62576 (난수, 실행마다 다름) |

책과 다르게 구현한 부분 (계산 방법은 같음):
- 몬테카를로 난수: 책은 `rand()` + 시각 seed → 이 모듈은 `seed` 인자 (같은 요청이면 같은 결과, 스레드 안전)
- 암묵적 FDM 경계조건: 책은 기울기 값(bu, bd)을 경계 노드 값으로 넣음 → 이 모듈은 기울기 조건으로 행렬에 반영. 격자 끝이 충분히 멀어 결과는 같음
- 삼중대각 풀이: n×n 행렬 대신 세 대각선만 저장 (같은 소거·후진대입)

## 새 상품 추가

1. `{상품명}/` 폴더 생성 (PascalCase, 예: `BarrierOption`)
2. `Makefile`:
   ```make
   MODULE    := BarrierOption
   SRCS      := barrier_option.cpp c_api.cpp
   TEST_SRCS := test/test_main.cpp
   RUN_SRCS  := test/manual_test.cpp   # 선택
   include ../common.mk
   ```
3. 공개 헤더 `barrier_option_api.h` 에 C 함수 선언 (`EuropeanOption/european_option_api.h` 참고)
4. `c_api.cpp` 에서 함수 구현. 본문을 `cppmodule::guarded(err_buf, err_len, [&]{ ... })` 로 감싸면
   예외가 반환 코드로 바뀐다 (`std::invalid_argument` → -1, 그 밖의 예외 → -3)
5. Rust 서버에 어댑터 추가: `src/engine/cpp_products/barrier_option.rs` 를 만들고 `PRODUCTS` 에 등록
   (`european_option.rs` 참고). 어댑터가 없으면 서버는 그 `.so` 를 건너뛴다
6. Python 에서 쓰려면 `python/` 에 ctypes 래퍼 추가 (선택)
