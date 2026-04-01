#pragma once

#include <iostream>
#include<boost/algorithm/string.hpp>
#include <string>
#include <unistd.h>
#include<vector>
#include<atomic>
#include<fstream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <ctime>

namespace ns_util
{
    const std::string temp_path = "./temp/";

    class TimeUtil
    {
    public:
        //获取当前时间戳对应的格式化日期时间
        static std::string GetTimeNow()
        {
            time_t now = time(nullptr);
            struct tm tm_time;
            localtime_r(&now, &tm_time); // 按系统时区转本地时间

            char buf[32] = {0};
            // 你可选格式：
            // "%Y-%m-%d %H:%M:%S"  -> 2026-03-24 14:30:59
            // "%Y%m%d_%H%M%S"      -> 20260324_143059（适合文件名）
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_time);

            return std::string(buf);
        }
        //获取秒级时间戳
        static std::string GetTimeStamp()
        {
            struct timeval _time;
            gettimeofday(&_time,nullptr);
            return std::to_string(_time.tv_sec);
        }
        //获取毫秒级时间戳
        static std::string GetTimeMs()
        {
            struct timeval _time;
            gettimeofday(&_time,nullptr);
            return std::to_string(_time.tv_sec*1000+_time.tv_usec/1000);
        }
    };

    class PathUtil
    {
    public:
        static std::string AddSuffix(const std::string &file_name, const std::string &suffix)
        {
            std::string path_name = temp_path;
            path_name += file_name;
            path_name += suffix;
            return path_name;
        }

    public:
        // 编译时需要的临时文件

        // 构建源文件路径+后缀的完整文件名
        // 123  -> ./temp/123.cpp
        static std::string Src(const std::string &file_name)
        {
            return AddSuffix(file_name, ".cpp");
        }
        // 构建可执行程序的完整路径+后缀名
        static std::string Exe(const std::string &file_name)
        {
            return AddSuffix(file_name, ".exe");
        }
        // 存储编译错误的对应完整文件路径
        static std::string CompilerError(const std::string &file_name)
        {
            return AddSuffix(file_name, ".compile_error");
        }

    public:
        // 运行时需要的临时文件

        // 存储运行时错误信息的完整文件路径
        static std::string Stderr(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stderr");
        }
        // 存储输出结果的完整文件路径
        static std::string Stdout(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdout");
        }
        // 存储输入参数的完整文件路径
        static std::string Stdin(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdin");
        }
    };

    class FileUtil
    {
    public:
        static bool IsFileExists(const std::string &path_name)
        {
            struct stat st; // 输出型参数，可以获取文件的属性
            if (stat(path_name.c_str(), &st) == 0)
            {
                // 获取文件属性成功，意味着文件已经存在，
                return true;
            }
            // 注意返回-1说明文件不存在
            return false;
        }
        // 毫秒级时间戳+原子性递增唯一值来保证唯一性。
        static std::string UniqFileName()
        {
            static std::atomic_llong id(0);//原子库保证数据是原子性增长
            id++;
            std::string ms=TimeUtil::GetTimeMs();
            std::string uniq_id=std::to_string(id);
            return ms+"_"+uniq_id;
        }
        // 写入代码
        static bool WriteFile(const std::string &target, const std::string &content)
        {
            //默认就是out，这里可以不写
            std::ofstream out(target,std::ios::out);
            if(!out.is_open())
            {
                //打开失败
                return false;
            }
            out.write(content.c_str(),content.size());
            out.close();
            return true;
        }
        // 读取文件内容,keep是表示是否需要保存流里的分隔符\n
        static bool ReadFile(const std::string &target,std::string *content,bool keep=false)
        {
            content->clear();
            //默认就是std::ios::in
            std::ifstream in(target);
            if(!in.is_open())
            {
                //打开失败
                return false;
            }
            std::string line;
            //getline不保存分隔符
            //getline内部重载了强制类型转化，可以把返回值当bool用
            while(std::getline(in,line))//按行读取
            {
                (*content)+=line;
                (*content)+=(keep?"\n":"");
            }
            in.close();
            return true;
        }
    };

    class StringUtil
    {
    public:
        //str是输入型参数，要切分的字符串
        //target保存切分后的结果
        //sep是指定的分隔符
        static void SplitString(const std::string &str,std::vector<std::string>*target,const std::string &sep)
        {
            //boost split
            boost::split((*target),str,boost::is_any_of(sep),boost::algorithm::token_compress_on);
        }
    };

}