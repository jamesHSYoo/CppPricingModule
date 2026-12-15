"""EuropeanOption.so 를 Python 에서 부르는 래퍼 (표준 라이브러리 ctypes 만 사용).

C 함수 european_option_price (european_option_api.h) 에 인자를 그대로 넘긴다.

    from european_option import EuropeanOption
    eo = EuropeanOption()                       # 기본: ../build/EuropeanOption.so
    eo.price("call", spot=100, strike=110, maturity=1, rate=0.05, dividend=0.01,
             volatility=0.3, method="trinomial", n_step=200)
    # → 9.536233...  (책 [그림 15-1] Trinomial 9.53623)

실패하면 EuropeanOptionError (code: -1 입력 오류, -3 계산 오류, -9 알 수 없는 오류).
명령줄 실행: python european_option.py [.so 경로]  → 책 예제를 방법별로 계산해 출력
"""

import ctypes
import os
from pathlib import Path

# european_option_api.h 와 같은 값
CALL, PUT = 1, -1
METHODS = {
    "analytic": 0,
    "monte_carlo": 1,
    "binomial": 2,
    "lognormal_binomial": 3,
    "trinomial": 4,
    "implicit_fdm": 5,
}
DEFAULT_N_STEP = 200
DEFAULT_N_SIM = 30000
DEFAULT_N_SPOT = 400
DEFAULT_SEED = 1

_DEFAULT_LIB = Path(__file__).resolve().parent.parent / "build" / "EuropeanOption.so"


class EuropeanOptionError(RuntimeError):
    def __init__(self, code, message):
        super().__init__(f"{message} (code {code})")
        self.code = code


class EuropeanOption:
    def __init__(self, lib_path=None):
        path = lib_path or os.environ.get("EUROPEAN_OPTION_LIB") or _DEFAULT_LIB
        self._lib = ctypes.CDLL(str(path))
        f = self._lib.european_option_price
        f.argtypes = [
            ctypes.c_int32,  # option_type
            ctypes.c_double,  # spot
            ctypes.c_double,  # strike
            ctypes.c_double,  # maturity
            ctypes.c_double,  # rate
            ctypes.c_double,  # dividend
            ctypes.c_double,  # volatility
            ctypes.c_int32,  # method
            ctypes.c_int32,  # n_step
            ctypes.c_int64,  # n_sim
            ctypes.c_int32,  # n_spot
            ctypes.c_uint64,  # seed
            ctypes.POINTER(ctypes.c_double),  # out_price
            ctypes.c_char_p,  # err_buf
            ctypes.c_int32,  # err_len
        ]
        f.restype = ctypes.c_int32
        self._f = f

    def price(
        self,
        option_type,
        spot,
        strike,
        maturity,
        rate,
        dividend,
        volatility,
        method="analytic",
        n_step=DEFAULT_N_STEP,
        n_sim=DEFAULT_N_SIM,
        n_spot=DEFAULT_N_SPOT,
        seed=DEFAULT_SEED,
    ):
        """option_type: "call" | "put" (또는 1 | -1). method: METHODS 의 이름 또는 번호."""
        if isinstance(option_type, str):
            option_type = {"call": CALL, "put": PUT}.get(option_type.lower(), 0)
        if isinstance(method, str):
            if method not in METHODS:
                raise EuropeanOptionError(-1, f"unknown method {method!r}; one of {list(METHODS)}")
            method = METHODS[method]
        out = ctypes.c_double()
        err = ctypes.create_string_buffer(512)
        rc = self._f(
            option_type, spot, strike, maturity, rate, dividend, volatility,
            method, n_step, n_sim, n_spot, seed, ctypes.byref(out), err, len(err),
        )
        if rc != 0:
            raise EuropeanOptionError(rc, err.value.decode("utf-8", "replace"))
        return out.value


if __name__ == "__main__":
    import sys

    eo = EuropeanOption(sys.argv[1] if len(sys.argv) > 1 else None)
    # 책 『C++언어를 이용한 파생상품의 이해』 [그림 15-1] (인쇄 252쪽) 예제
    book = {"analytic": 9.52957, "monte_carlo": 9.62576, "binomial": 9.53539,
            "lognormal_binomial": 9.53527, "trinomial": 9.53623, "implicit_fdm": 9.52378}
    for name in METHODS:
        p = eo.price("call", 100, 110, 1, 0.05, 0.01, 0.3, method=name)
        print(f"{name:20s} {p:10.6f}   (책 {book[name]:.5f})")
    try:
        eo.price("call", -1, 110, 1, 0.05, 0.01, 0.3)
    except EuropeanOptionError as e:
        print("오류 예:", e)
