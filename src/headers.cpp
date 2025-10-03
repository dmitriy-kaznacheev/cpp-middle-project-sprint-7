#include "headers.h"

#include <algorithm>
#include <charconv>
#include <ranges>
#include <string_view>
#include <system_error>

using namespace std::string_view_literals;
using namespace std::string_literals;

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback &&callback) {
    constexpr auto header_parser = [](const auto &header_rng) {
        auto header_str = std::string_view{header_rng.begin(), header_rng.end()};
        auto separator = ": "sv;
        auto separator_pos = header_str.find(separator);
        auto is_valid_header{separator_pos != std::string_view::npos};
        std::optional<std::pair<std::string_view, std::string_view>> header{};
        if (is_valid_header) {
            header = std::make_pair(header_str.substr(0, separator_pos),
                                    header_str.substr(separator_pos + separator.size()));
        }
        return header;
    };

    auto headers = req | 
                   std::views::split("\r\n"sv) | 
                   std::views::drop(1) |
                   std::views::take_while([](const auto &header_rng) { return !header_rng.empty(); }) |
                   std::views::transform(header_parser) |
                   std::views::filter([](const auto &header) { return header.has_value(); });

    std::ranges::for_each(headers, [&callback](const auto &header) { callback(header->first, header->second); });
}

std::pair<std::string, std::string> findHostPort(std::string_view req) {
    auto host_port = std::pair<std::string, std::string>{};
    auto find_host_port = [&host_port](std::string_view key, std::string_view value) {
        if (key == "Host"s) {
          auto separator = ":"sv;
          auto separator_pos = value.find(separator);
          auto is_port_contained{separator_pos != std::string_view::npos};
          if (is_port_contained) {
              host_port.first = value.substr(0, separator_pos);
              host_port.second = value.substr(separator_pos + separator.size());
          } else {
              host_port.first = value;
              host_port.second = "80";
          }
        }
    };
    iterHeaders(req, find_host_port);
    return host_port;
}

std::optional<size_t> findContentLength(std::string_view rsp) {
    std::optional<size_t> content_length{};
    auto find_content_length = [&content_length](std::string_view key, std::string_view value) {
        if (key == "Content-Length"s) {
            size_t length{};
            auto result = std::from_chars(value.data(), value.data() + value.size(), length);
            if (result.ec == std::errc()) {
              content_length = length;
            }
        }
    };
    iterHeaders(rsp, find_content_length);
    return content_length;
}
