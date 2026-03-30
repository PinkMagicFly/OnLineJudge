#pragma once

#include<iostream>
#include<unistd.h>
#include<sys/wait.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>

#include"../comm/util.hpp"
#include"../comm/log.hpp"

//只负责进行代码的编译

namespace ns_compiler
{
    //引入路径拼接功能
    using namespace ns_util;
    using namespace ns_log;//引入日志功能

    class Compiler
    {
    public:
        Compiler()
        {}
        ~Compiler()
        {}
        //返回值：编译成功为true，否则为false
        //输入参数为要编译的文件名
        //temp目录下需要3种文件，源代码文件.cc，可执行程序.exe，存储编译出错信息的文件.stderr

        static bool Compile(const std::string&file_name)
        {
            pid_t pid=fork();
            if(pid<0)
            {
                LOG(ERROR) <<"内部错误，创建子进程失败\n";
                return false;
            }
            if(pid==0)
            {
                umask(0);//保证文件权限的默认值是统一的
                //打开存储编译错误信息的文件
                //文件不存在就创建，对文件进行写入操作。文件权限指定创建者可读可写，其他人只读
                int _stderr=open(PathUtil::CompilerError(file_name).c_str(),O_CREAT|O_WRONLY,0644);
                if(_stderr<0)
                {
                    //文件打开/创建失败
                    LOG(WARNING)<<"没有成功形成compile_error文件"<<"\n";
                    exit(1);
                }
                //把子进程的标准错误重定向到_stderr
                dup2(_stderr,2);

                //子进程,调用编译器，完成对代码的编译工作
                execlp("g++","g++","-o",PathUtil::Exe(file_name).c_str(),
                PathUtil::Src(file_name).c_str(),"-std=c++11",nullptr);
                LOG(ERROR)<<"启动编译器g++失败，可能是参数错误"<<"\n";
                exit(2);
            }
            else
            {
                //父进程
                waitpid(pid,nullptr,0);
                //编译是否成功,就看有没有形成对应的可执行程序即可
                if(FileUtil::IsFileExists(PathUtil::Exe(file_name)))
                {
                    LOG(INFO)<<PathUtil::Src(file_name)<<" 编译成功"<<"\n";
                    return true;
                }
            }

            LOG(ERROR)<<"编译失败，没有形成可执行程序"<<"\n";
            return false;
        }
    };
}
