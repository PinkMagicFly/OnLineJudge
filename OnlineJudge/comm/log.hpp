#pragma once

#include<iostream>
#include<string>

#include"util.hpp"

namespace ns_log
{
    using namespace ns_util;

    enum
    {
        INFO,
        DEBUG,
        WARNING,
        ERROR,
        FATAL
    };
    
    //加inline是因为log函数调用频率很高，为了在调用点直接展开，省掉“压栈/跳转/返回”的函数开销。
    inline std::ostream& Log(const std::string &level,const std::string&file_name,int line)
    {
        //添加日志等级
        std::string message ="[";
        message+=level;
        message+="]";

        //添加报错文件名称
        message +="[";
        message+=file_name;
        message+="]";

        //添加报错行数
        message +="[";
        message+=std::to_string(line);
        message+="]";

        //添加报错时间
        message +="[";
        message+=TimeUtil::GetTimeNow();
        message+="]";

        std::cout<<message;//注意不要endl，会强制刷新的，不刷新的话，内容会存在cout的缓冲区里。

        return std::cout;
    }
    //注意，#level会将level宏自动转化字符串
    //LOG(INFO); ->>>Log("INFO", __FILE__, __LINE__);
    //用法：LOG(INFO)<<"message"<<"\n";即开放式日志
    #define LOG(level) Log(#level,__FILE__,__LINE__)
}