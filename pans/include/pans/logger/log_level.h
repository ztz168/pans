#ifndef PANS_INCLUDEPANS_LOGGER_LOG_LEVEL_H
#define PANS_INCLUDEPANS_LOGGER_LOG_LEVEL_H


#include <cstdint>
#include <string_view>
#include "pans/export.h"

namespace pans{

class PANS_API LogLevel final{
public:
    enum class Level : std::uint8_t{
        //LOG_LEVEL_TRACE = 0,
        LOG_LV_DEBUG=1,  //记录调试细节，如变量值，程序流程等
        LOG_LV_INFO=2,   //记录正常运行信息，服务启动/数据库连接成功等
        LOG_LV_WARN=3,   //可能存在问题，但是程序还能运行
        LOG_LV_ERROR=4,  //操作失败/功能异常
        LOG_LV_FATAL=5,  //严重故障
        LOG_LV_OFF=6,    //关闭日志
    };
    
    [[nodiscard]] static std::string_view ToString(Level level) noexcept;
    [[nodiscard]] static Level FromString(std::string_view level) noexcept;
};


};




#endif // PANS_INCLUDEPANS_LOGGER_LOG_LEVEL_H