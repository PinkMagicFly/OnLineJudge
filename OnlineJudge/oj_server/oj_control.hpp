#pragma once

#include<iostream>
#include<string>
#include<vector>
#include<mutex>
#include<assert.h>
#include<fstream>

#include "oj_model.hpp"
#include"oj_view.hpp"

namespace ns_control
{
    using namespace ns_model;
    using namespace ns_view;
    
    //提供服务的主机
    class Machine
    {
    public:
        std::string ip;     //编译服务的ip
        int port;           //编译服务的port
        uint64_t load;      //编译服务的负载
        std::mutex *mtx;    //c++的mutex禁止拷贝，必须以指针形式
    public:
        Machine():ip(""),port(0),load(0),mtx(nullptr)
        {}
        ~Machine(){}
    };

    const std::string service_machine="./conf/service_machine.conf";

    //负载均衡模块
    class LoadBlance
    {
    private:
        //可以给我们提供编译服务的所有主机
        //每一台主机都有自己的vector下标，充当当前主机的ID
        std::vector<Machine>machines;   
        //所有在线的主机id
        std::vector<int>online;
        //所有离线的主机id
        std::vector<int>offline;      
        //保证LoadBlance的数据安全，因为大量请求到了，可能会有大量并发对online，offline的访问
        std::mutex mtx;
    public:
        LoadBlance()
        {
            assert(LoadConf(service_machine));
            LOG(INFO)<<"加载 "<<service_machine<<" 成功"<<"\n";
        }
        ~LoadBlance()
        {}
    public:
        bool LoadConf(const std::string &machine_conf)
        {
            std::ifstream in(machine_conf);
            if(!in.is_open())
            {
                LOG(FATAL)<<"加载：" <<machine_conf<<"失败"<<"\n";
                return false;
            }

            std::string line;
            while(std::getline(in,line))
            {
                std::vector<std::string>tokens;
                StringUtil::SplitString(line,&tokens,":");
                if(tokens.size()!=2)
                {
                    LOG(WARNING)<<" 切分"<<line<<" 失败"<<"\n";
                    continue;
                }
                Machine m;
                m.ip=tokens[0];
                m.port=stoi(tokens[1]);
                m.load=0;
                m.mtx=new std::mutex();

                online.push_back(machines.size());
                machines.push_back(m);
            }

            in.close();
            return true;
        }
        bool SmartChoice(int *id,Machine**m)
        {
            //1.使用选择好的主机（更新该主机的负载）
            //2.我们可能需要离线该主机
            mtx.lock();
            ///负载均衡的算法有很多，比如随机数+hash，亦或者是轮训+hash
            int online_num=online.size();
            if(online_num==0)
            {
                mtx.unlock();
                LOG(FATAL)<<"所有的后端编译主机已经离线，请尽快查看"<<"\n";
                return false;
            }
            //通过遍历的方式，找到所有负载最小的机器
            uint64_t min_load=machines[online[0]].load;
            *id=online[0];
            *m=&machines[online[0]];
            for(int i=0;i<online_num;i++)
            {
                if(min_load<machines[online[i]].load)
                {
                    min_load=machines[online[i]].load;
                    *id=online[i];
                    *m=&machines[online[i]];
                }
            }
            mtx.unlock();
        }
        void OfflineMachine()
        {

        }
        void OnlineMachine()
        {

        }
    };
    //业务核心逻辑的控制器
    class Control
    {
    private:
        Model _model;//提供后台数据
        View _view;//提供html渲染功能
    public:
        Control()
        {}
        ~Control()
        {}
    public:
        //根据题目数据构建网页
        //html::输出型参数
        bool AllQuestions(std::string *html)
        {
            bool ret=true;
            std::vector<Question>out;
            if(_model.GetAllQuestions(&out))
            {
                //获取题目信息成功，将所有的题目数据构建成网页
                _view.AllExpandHtml(out,html);
            }
            else
            {
                *html="获取题目失败，形成题目列表失败";
                ret=false;
            }
            return ret;
        }
        //获取指定题目，返回相应html网页
        bool OneQuestion(const std::string number,std::string *html)
        {
            bool ret=true;
            Question q;
            if(_model.GetOneQuestion(number,&q))
            {
                //获取指定题目信息成功，将指定的题目数据构建成网页
                _view.OneExpandHtml(q,html);

            }
            else
            {
                *html="指定题目："+number+"不存在！";
                ret=false;
            }
            return ret;
        }
        //id:题目编号，比如100
        //code:用户提价的代码,比如#include<.....
        //input:本次输入
        void Judge(const std::string in_json,std::string *out_json)
        {
            //1.in_json进行反序列化，得到id，code，input
            //2.这里采用比赛oj，不需要进行代码拼接，如果采用力扣形式，需要拼接代码
            //3.选择负载最低的主机(差错处理)
            //4.发起http请求，得到结果
            //5.将结果赋值给*out_json

        }

    };
}