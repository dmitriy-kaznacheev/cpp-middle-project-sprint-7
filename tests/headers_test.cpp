#include "headers.h"
#include <gtest/gtest.h>
#include <utility>

using namespace std::string_view_literals;
using namespace std::string_literals;

class FindContentLength final {
public:
    FindContentLength(size_t &length) : length_{length} {}
    bool operator==(const FindContentLength &rhs) const { return length_ == rhs.length_; }
    bool operator==(size_t length) const { return length_ == length; }
    operator size_t() const { return length_; }
    void operator()(std::string_view key, std::string_view value) {
        if (key == "Content-Length"s) {
            size_t length{};
            auto result = std::from_chars(value.data(), value.data() + value.size(), length);
            if (result.ec == std::errc()) {
                length_ = length;
            }
        }
    }

private:
    size_t &length_;
};

TEST(iterHeaders, Empty) {
    const auto rsp = ""sv;

    auto actual = 0uz;
    auto expected = 0uz;
    iterHeaders(rsp, FindContentLength{expected});

    EXPECT_EQ(actual, expected);
}

TEST(iterHeaders, SkipRequestLine) {
    const auto rsp = "HTTP/1.1 200 OK\r\nHost: example.com:8080\r\n\r\n"sv;

    auto actual = 0uz;
    auto expected = 0uz;
    iterHeaders(rsp, FindContentLength{expected});

    EXPECT_EQ(actual, expected);
}

TEST(iterHeaders, SingleHeader) {
    const auto rsp = "HTTP/1.1 200 OK\r\nContent-Length: 7777\r\n\r\n"sv;

    auto actual = 7777uz;
    auto expected = 0uz;
    iterHeaders(rsp, FindContentLength{expected});

    EXPECT_EQ(actual, expected);
}

TEST(iterHeaders, MultipleHeaders) {
    const auto rsp = "HTTP/1.1 200 OK\r\nHost: example.com:8080\r\nContent-Length: 7777\r\n\r\n"sv;

    auto actual = 7777uz;
    auto expected = 0uz;
    iterHeaders(rsp, FindContentLength{expected});

    EXPECT_EQ(actual, expected);
}

TEST(iterHeaders, MultipleSameHeaders) {
    const auto rsp = "HTTP/1.1 200 OK\r\nContent-Length: 8888\r\nContent-Length: 7777\r\n\r\n"sv;

    auto actual = 7777uz;
    auto expected = 0uz;
    iterHeaders(rsp, FindContentLength{expected});

    EXPECT_EQ(actual, expected);
}

TEST(findHostPort, Simple) {
    const auto req = "GET / HTTP/1.1\r\nHost: example.com:8080\r\n\r\n"sv;

    auto actual = std::make_pair("example.com"s, "8080"s);
    auto expected = findHostPort(req);

    EXPECT_EQ(actual, expected);
}

TEST(findHostPort, NoHost) {
    const auto req = "GET / HTTP/1.1\r\n\r\n"sv;

    auto actual = std::make_pair(""s, ""s);
    auto expected = findHostPort(req);

    EXPECT_EQ(actual, expected);
}

TEST(findHostPort, NoPort) {
    const auto req = "GET / HTTP/1.1\r\nHost: example.com\r\n\r\n"sv;

    auto actual = std::make_pair("example.com"s, "80"s);
    auto expected = findHostPort(req);

    EXPECT_EQ(actual, expected);
}

TEST(findContentLength, Simple) {
    const auto rsp = "HTTP/1.1 200 OK\r\nContent-Length: 7777\r\n\r\n"sv;

    auto actual = 7777zu;
    auto expected = findContentLength(rsp);

    EXPECT_TRUE(expected.has_value());
    EXPECT_EQ(actual, expected);
}

TEST(findContentLength, NoContentLength) {
    const auto rsp = "HTTP/1.1 200 OK\r\n\r\n"sv;

    auto expected = findContentLength(rsp);

    EXPECT_FALSE(expected.has_value());
}

TEST(findContentLength, InvalidValue) {
    const auto rsp = "HTTP/1.1 200 OK\r\nContent-Length: not-a-number\r\n\r\n"sv;

    auto expected = findContentLength(rsp);

    EXPECT_FALSE(expected.has_value());
}

TEST(findContentLength, TooLargeValue) {
  const auto rsp = "HTTP/1.1 200 OK\r\nContent-Length: 18446744073709551616\r\n\r\n"sv;
  // 18446744073709551616 == std::numeric_limits<std::size_t>::max + 1

    auto expected = findContentLength(rsp);

    EXPECT_FALSE(expected.has_value());
}
