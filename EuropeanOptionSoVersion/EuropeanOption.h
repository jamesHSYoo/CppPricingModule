// EuropeanOption.so / .dll 이 외부에 공개하는 함수 선언
//
// EuropeanOption.cpp 와 테스트 파일이 이 헤더를 함께 쓴다.
// 함수 인자를 바꾸면 이 파일과 EuropeanOption.cpp 를 똑같이 고친다.

#pragma once

extern "C" double EuropeanOptionPricer(int valuationDate, double *tenors, double *riskfreeRates, int n_riskfreerates);
