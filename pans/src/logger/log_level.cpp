#include"pans/logger/log_level.h"
#include <algorithm>
#include <cctype>
#include<string>
#include <array>


namespace pans{
    std::string_view LogLevel::ToString(Level level) noexcept{
        #define XX(x) case Level::LOG_LV_##x: return #x;
            switch(level){
                XX(DEBUG)
                XX(INFO)
                XX(WARN)
                XX(ERROR)
                XX(FATAL)
                XX(OFF)
                default: return "UNKNOWN";
            }
        #undef XX 
        return "UNKNOWN";
    };

    LogLevel::Level LogLevel::FromString(std::string_view level) noexcept{
         // 最长 "ERROR" 都 <= 6，超出不可能是合法值
        if (level.size() > 6) return Level::LOG_LV_OFF;
        // 将输入字符串转换为大写形式
        std::array<char, 6> normalized{};
        std::transform(level.begin(), level.end(), normalized.begin(), [](unsigned char c){ 
            return static_cast<char>(std::toupper(c));
         });
        const std::string_view str(normalized.data(), level.size());
            #define XX(x) if(str == #x) return Level::LOG_LV_##x;
                XX(DEBUG)
                XX(INFO)
                XX(WARN)
                XX(ERROR)
                XX(FATAL)
                XX(OFF)
            #undef XX
        return Level::LOG_LV_OFF;
    };
}