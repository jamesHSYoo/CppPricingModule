// EuropeanOption 모듈의 C ABI 진입점 (Rust 서버가 libloading 으로 호출).
//
// 요청 예:
//   {"product":"european_option",
//    "params":{"option_type":"call","spot":100,"strike":100,"maturity":1,
//              "rate":0.05,"dividend":0.0,"volatility":0.2}}
//   dividend 는 생략 가능 (기본 0)
// 응답 예:
//   {"greeks":{"delta":..,"gamma":..,"rho":..,"theta":..,"vega":..},"price":10.45058..}

#include <string>

#include "../common/c_api.hpp"
#include "european_option.hpp"

namespace {

using cppmodule::json::Value;

european_option::OptionType parse_type(const Value& params) {
    const std::string& t = params.at("option_type").as_string("option_type");
    if (t == "call") return european_option::OptionType::Call;
    if (t == "put") return european_option::OptionType::Put;
    throw std::invalid_argument("option_type must be 'call' or 'put' (got '" + t + "')");
}

Value price_european(const Value& params) {
    european_option::Params p{};
    p.type = parse_type(params);
    p.spot = params.at("spot").as_number("spot");
    p.strike = params.at("strike").as_number("strike");
    p.maturity = params.at("maturity").as_number("maturity");
    p.rate = params.at("rate").as_number("rate");
    p.dividend = params.number_or("dividend", 0.0);
    p.volatility = params.at("volatility").as_number("volatility");

    const european_option::Result r = european_option::price(p);

    Value greeks = Value::object();
    greeks.set("delta", r.delta);
    greeks.set("gamma", r.gamma);
    greeks.set("vega", r.vega);
    greeks.set("theta", r.theta);
    greeks.set("rho", r.rho);

    Value out = Value::object();
    out.set("price", r.price);
    out.set("greeks", std::move(greeks));
    return out;
}

}  // namespace

CPPMODULE_EXPORT int price_json(const char* request_json, char* out_buf, int out_len) {
    return cppmodule::run_price_json(request_json, out_buf, out_len,
                                     [](const std::string& product, const Value& params) -> Value {
                                         if (product == "european_option") return price_european(params);
                                         throw cppmodule::UnknownProduct("product '" + product +
                                                                         "' not supported by EuropeanOption module");
                                     });
}
