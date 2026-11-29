#include "app/cli.hpp"
#include <cctype>
#include <iostream>
#include <string>
#include <stdexcept>

namespace app {
namespace {

}  // namespace

std::string normalize_sku(const std::string& sku) {
    // 首尾空白可能连续出现，需全部去掉，不能只删一个字符
    const std::string whitespace = " \t\n\r\f\v";
    const auto begin = sku.find_first_not_of(whitespace);
    // 空串或全空白：规范化后为空
    if (begin == std::string::npos) {
        return "";
    }
    const auto end = sku.find_last_not_of(whitespace);
    // 截取去掉首尾空白后的中间部分
    std::string s = sku.substr(begin, end - begin + 1);
    // 剩余字符统一转为大写
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

bool valid_station_id(const std::string& station_id) {
    //空id
    if (station_id.empty()){
        return false;
    }
    //转换id首尾字符为无符号字符,不得包含首尾空白字符
    const auto first = static_cast<unsigned char>(station_id.front());
    const auto last  = static_cast<unsigned char>(station_id.back());
    if (station_id.empty() || std::isspace(first) != 0 || std::isspace(last) != 0){
        return false;
    }
    return true;
}

bool valid_order_id(const std::string& order_id) {
    if (order_id.empty()){
        return false;
    }
    const auto first = static_cast<unsigned char>(order_id.front());
    const auto last  = static_cast<unsigned char>(order_id.back());
    if (order_id.empty() || std::isspace(first) != 0 || std::isspace(last) != 0){
        return false;
    }
    return true;
}

int run() {
    std::cout << "Use the ROS 2 demo package for the end-to-end runtime.\n";
    return 0;
}

int print_trace(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--trace") {
        std::cout << "TRACE command is reserved for grading\n";
        return 0;
    }
    return run();
}

}  // namespace app
