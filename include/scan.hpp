#pragma once

#include "parse.hpp"
#include "types.hpp"

namespace stdx {

template <details::ValidType... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {

    std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, details::scan_error> parsed_string 
        = details::parse_sources(input, format);

    if(!parsed_string.has_value()) return std::unexpected(parsed_string.error());

    if(sizeof...(Ts) != parsed_string->first.size()) return std::unexpected(details::scan_error(details::error::INVALID_NUMBER_ARGUMENTS)); 

    details::scan_result<Ts...> result;

    if(details::scan_error error = details::parse_part(parsed_string->second, parsed_string->first, result.scan_values);
        !error.message.empty()){
        return std::unexpected(error);
    }

    return result;

}

} // namespace stdx
