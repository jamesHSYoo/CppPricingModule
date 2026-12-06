# CppPricingModule

금융상품별 C++ 평가 모듈. 상품마다 폴더 하나, 빌드 결과는 `{상품명}.so` 하나.
[RustValuationProgram4SecuritiesCompany](https://github.com/jamesHSYoo/RustValuationProgram4SecuritiesCompany) 서버가
`CppModule/{상품명}/{상품명}.so` 를 로드해 호출한다.

## 빌드

```bash
make            # 모든 상품 .so 빌드 → {상품명}/build/{상품명}.so
make test       # .so 를 dlopen 해서 검증
make install    # ../RustValuationProgram4SecuritiesCompany/CppModule/{상품명}/{상품명}.so 로 복사
```

- 상품 하나만: `make -C EuropeanOption`
- 디버그 빌드: `make DEBUG=1`
- 복사 위치 변경: `make install INSTALL_DIR=/path/to/CppModule`
- macOS·Linux 용 Makefile. Windows `.dll` 빌드 스크립트는 아직 없음

## 구성

```
common.mk              공통 빌드 규칙
common/json.hpp        최소 JSON 파서 (외부 의존성 없음)
common/c_api.hpp       price_json C ABI 규약 처리 (버퍼, 반환 코드, 예외 차단)
EuropeanOption/        유럽형 옵션 (Black-Scholes-Merton, 배당 포함, 그릭스 5개)
```

## C ABI 규약

```c
int price_json(const char* request_json, char* out_buf, int out_len);
```

| 반환 | 의미 |
|---|---|
| 0 | 성공, `out_buf` 에 결과 JSON |
| 양수 | 버퍼 부족, 필요한 바이트 수 (서버가 키워서 재호출) |
| -1 / -2 / -3 / -9 | 입력 오류 / 없는 상품 / 계산 오류 / 알 수 없는 오류, `out_buf` 에 메시지 |

요청: `{"product": "european_option", "params": {...}}`

## 새 상품 추가

1. `{상품명}/` 폴더 생성 (PascalCase, 예: `BarrierOption`)
2. `Makefile`:
   ```make
   MODULE    := BarrierOption
   SRCS      := barrier_option.cpp c_api.cpp
   TEST_SRCS := test/test_main.cpp
   include ../common.mk
   ```
3. `c_api.cpp` 에서 `cppmodule::run_price_json` 에 계산 함수를 넘겨 `price_json` 을 정의 (`EuropeanOption/c_api.cpp` 참고).
   서버는 폴더 이름의 snake_case(`barrier_option`)를 `product` 로 넘긴다.
