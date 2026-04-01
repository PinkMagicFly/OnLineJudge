#pragma once

#include<iostream>
#include<string>
#include<unistd.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<sys/wait.h>
#include<sys/time.h>
#include<sys/resource.h>

#include"../comm/log.hpp"
#include"../comm/util.hpp"

namespace ns_runner
{
    using namespace ns_log;
    using namespace ns_util;

    class Runner
    {
    public:
        Runner()
        {}
        ~Runner()
        {}
    public:
        //最大占用cpu时长和最大占用内存空间,s/KB
        static void SetProlimit(int cpu,int mem)
        {
            //设置CPU时长限制
            struct rlimit cpu_rlimit;
            cpu_rlimit.rlim_max=RLIM_INFINITY;
            cpu_rlimit.rlim_cur=cpu;
            setrlimit(RLIMIT_CPU,&cpu_rlimit);

            //设置内存限制
            struct rlimit mem_limit;
            mem_limit.rlim_max=RLIM_INFINITY;
            mem_limit.rlim_cur=mem*1024;//KB*1024=B
            setrlimit(RLIMIT_AS,&mem_limit);
        }
        //指明文件名即可，路径和后缀名由util类负责拼接
        //返回值>0表示程序异常，退出时收到了信号，返回值就是对应的信号编号
        //返回值==0：表示正常运行完毕，结果保持在对应的临时文件中
        //返回值<0：内部错误
        static int Run(const std::string &file_name,int cpu_limit,int mem_limit,std::string&input)
        {
            //这里只关心代码运行是否异常，至于结果是否正确，由上层处理
            //这里要把代码程序允许的3个流进行处理
            //标准输入：不处理，这里暂且不支持用户自定义测试用例
            //标准输出：程序运行完成，输出结果
            //标准错误：运行时错误信息

            std::string _execute =PathUtil::Exe(file_name);
            std::string _stdin   =PathUtil::Stdin(file_name);
            std::string _stdout  =PathUtil::Stdout(file_name);
            std::string _stderr  =PathUtil::Stderr(file_name);
            FileUtil::WriteFile(_stdin,input);
            umask(0);
            int _stdin_fd=open(_stdin.c_str(),O_CREAT|O_RDONLY,0644);
            int _stdout_fd=open(_stdout.c_str(),O_CREAT|O_WRONLY,0644);
            int _stderr_fd=open(_stderr.c_str(),O_CREAT|O_WRONLY,0644);
            

            if(_stdin_fd<0||_stdout_fd<0||_stderr_fd<0)
            {
                LOG(ERROR)<<"运行时打开标准文件失败"<<"\n";
                return -1;//代表文件打开失败
            }
            pid_t pid=fork();
            if(pid<0)
            {
                //创建子进程失败，记得先关闭文件描述符
                LOG(ERROR)<<"运行时创建子进程失败"<<"\n";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2;//表示创建子进程失败
            }
            else if(pid==0)
            {
                //子进程
                //重定向3个流
                dup2(_stdin_fd,0);
                dup2(_stdout_fd,1);
                dup2(_stderr_fd,2);

                SetProlimit(cpu_limit,mem_limit);//设置该子进程的CPU占用时长或内存占用,单位为秒和KB

                //第一个参数表示执行谁，第二个参数表示命令行里怎么执行
                execl(_execute.c_str(),_execute.c_str(),nullptr);
                exit(1);

            }
            else
            {
                //父进程不关心这3个流，关闭不影响子进程
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);

                //父进程关心子进程运行是否异常
                int status=0;
                waitpid(pid,&status,0);

                //LOG(INFO)<<"运行完毕，info: "<<(status&0x7F)<<"\n";

                return status&0x7F;
            }
        }
    };
}