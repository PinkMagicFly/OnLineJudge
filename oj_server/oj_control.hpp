#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <mutex>
#include <assert.h>
#include <fstream>
#include<algorithm>

// #include "oj_model_file.hpp"
#include "oj_model_sql.hpp"
#include "oj_view.hpp"

#include <jsoncpp/json/json.h>

namespace ns_control
{
    using namespace ns_model;
    using namespace ns_view;
    using namespace httplib;

    // 提供服务的主机
    class Machine
    {
    public:
        std::string ip;  // 编译服务的ip
        int port;        // 编译服务的port
        uint64_t load;   // 编译服务的负载
        std::mutex *mtx; // c++的mutex禁止拷贝，必须以指针形式
    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr)
        {
        }
        ~Machine() {}

    public:
        // 提高主机负载
        void IncLoad()
        {
            if (mtx)
            {
                mtx->lock();
                load++;
            }
            if (mtx)
                mtx->unlock();
        }
        // 减少主机负载
        void DecLoad()
        {
            if (mtx)
            {
                mtx->lock();
                load--;
            }
            if (mtx)
                mtx->unlock();
        }
        void ResetLoad()
        {
            if(mtx)
            {
                mtx->lock();
                load=0;
                mtx->unlock();
            }
        }
        // 获取主机负载，没有太大的意义，只是为了统一接口
        uint64_t Load()
        {
            uint64_t _load = 0;
            if (mtx)
            {
                mtx->lock();
                _load = load;
            }
            if (mtx)
                mtx->unlock();
            return _load;
        }
    };

    const std::string service_machine = "./conf/service_machine.conf";

    // 负载均衡模块
    class LoadBalance
    {
    private:
        // 可以给我们提供编译服务的所有主机
        // 每一台主机都有自己的vector下标，充当当前主机的ID
        std::vector<Machine> machines;
        // 所有在线的主机id
        std::vector<int> online;
        // 所有离线的主机id
        std::vector<int> offline;
        // 保证LoadBalance的数据安全，因为大量请求到了，可能会有大量并发对online，offline的访问
        std::mutex mtx;

    public:
        LoadBalance()
        {
            assert(LoadConf(service_machine));
            LOG(INFO) << "加载 " << service_machine << " 成功" << "\n";
        }
        ~LoadBalance()
        {
        }

    public:
        bool LoadConf(const std::string &machine_conf)
        {
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(FATAL) << "加载：" << machine_conf << "失败" << "\n";
                return false;
            }

            std::string line;
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, ":");
                if (tokens.size() != 2)
                {
                    LOG(WARNING) << " 切分" << line << " 失败" << "\n";
                    continue;
                }
                Machine m;
                m.ip = tokens[0];
                m.port = stoi(tokens[1]);
                m.load = 0;
                m.mtx = new std::mutex();

                online.push_back(machines.size());
                machines.push_back(m);
            }

            in.close();
            return true;
        }
        bool SmartChoice(int *id, Machine **m)
        {
            // 1.使用选择好的主机（更新该主机的负载）
            // 2.我们可能需要离线该主机
            mtx.lock();
            /// 负载均衡的算法有很多，比如随机数+hash，亦或者是轮训+hash
            int online_num = online.size();
            if (online_num == 0)
            {
                mtx.unlock();
                LOG(FATAL) << "所有的后端编译主机已经离线，请尽快查看" << "\n";
                return false;
            }
            // 通过遍历的方式，找到所有负载最小的机器
            uint64_t min_load = machines[online[0]].Load();
            *id = online[0];
            *m = &machines[online[0]];
            for (int i = 1; i < online_num; i++)
            {
                uint64_t temp_load = machines[online[i]].Load();
                if (min_load > temp_load)
                {
                    min_load = temp_load;
                    *id = online[i];
                    *m = &machines[online[i]];
                }
            }
            mtx.unlock();
            return true;
        }
        // 离线主机
        void OfflineMachine(int id)
        {
            mtx.lock();
            for (auto iter = online.begin(); iter != online.end(); iter++)
            {
                if (*iter == id)
                {
                    machines[id].ResetLoad();//重启负载
                    // 顺序很重要，先删的话，迭代器就失效了
                    offline.push_back(*iter);
                    online.erase(iter);
                    break;
                }
            }
            mtx.unlock();
        }
        // 上线主机
        void OnlineMachine()
        {
            // 统一上线
            mtx.lock();
            online.insert(online.end(),offline.begin(),offline.end());
            offline.erase(offline.begin(),offline.end());
            mtx.unlock();

            LOG(INFO)<<"所有的主机又上线了 "<<"\n";
        }
        // 测试用，展示主机列表
        void ShowMachines()
        {
            mtx.lock();
            std::cout << "当前在线主机列表: ";
            for (auto &id : online)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;

            std::cout << "当前离线主机列表: ";
            for (auto &id : offline)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;
            mtx.unlock();
        }
    };
    // 业务核心逻辑的控制器
    class Control
    {
    private:
        Model _model;              // 提供后台数据
        View _view;                // 提供html渲染功能
        LoadBalance _load_balance; // 核心负载均衡器
    public:
        Control()
        {
        }
        ~Control()
        {
        }

    public:
        //手动主机上线
        void RecoveryMachine()
        {
            _load_balance.OnlineMachine();
        }
        // 根据题目数据构建网页
        // html::输出型参数
        bool AllQuestions(std::string *html)
        {
            bool ret = true;
            std::vector<Question> out;
            if (_model.GetAllQuestions(&out))
            {
                // 获取题目信息成功，将所有的题目数据构建成网页
                //将题目按编号排序后发出
                sort(out.begin(),out.end(),[](const Question &a,const Question &b){
                    return std::stoi(a.number)<std::stoi(b.number);
                });
                _view.AllExpandHtml(out, html);
            }
            else
            {
                *html = "获取题目失败，形成题目列表失败";
                ret = false;
            }
            return ret;
        }
        // 获取指定题目，返回相应html网页
        bool OneQuestion(const std::string number, std::string *html)
        {
            bool ret = true;
            Question q;
            if (_model.GetOneQuestion(number, &q))
            {
                // 获取指定题目信息成功，将指定的题目数据构建成网页
                _view.OneExpandHtml(q, html);
            }
            else
            {
                *html = "指定题目：" + number + "不存在！";
                ret = false;
            }
            return ret;
        }
        // code:用户提价的代码,比如#include<.....
        // input:本次输入
        void Judge(const std::string &number, const std::string in_json, std::string *out_json)
        {
            Question q;
            _model.GetOneQuestion(number, &q);
            // 选择负载最低的主机(差错处理)
            // 规则：一直选择，直到主机可用，否则就是全部挂掉
            int cnt = 10;
            while (cnt--)
            {
                int id = 0;
                Machine *m = nullptr;
                if (!_load_balance.SmartChoice(&id, &m))
                {
                    break;
                }
                LOG(INFO) << " 选择主机成功， 主机id: " << id << " 详情: " << m->ip << ":" << m->port <<" 当前负载："<<m->load<< "\n";
                int flag = 0;
                // 1.in_json进行反序列化，得到code，input
                //  解析 JSON 字符串
                Json::Value in_value;
                std::stringstream ss(in_json);         // 将字符串转换为字符串流
                Json::CharReaderBuilder readerBuilder; // 创建CharReaderBuilder对象
                std::string errors;                    // 用于存储错误信息
                // 使用 parseFromStream 从流中读取并解析 JSON 数据
                bool parsingSuccessful = Json::parseFromStream(readerBuilder, ss, &in_value, &errors);
                std::string input=in_value["input"].asString();
                // 2.这里采用比赛oj，不需要进行代码拼接，如果采用力扣形式，需要拼接代码
                Json::Value compile_value;
                compile_value["code"] = in_value["code"].asString();
                compile_value["input"] = input;
                compile_value["cpu_limit"] = q.cpu_limit;
                compile_value["mem_limit"] = q.mem_limit;
                compile_value["test_path"]=q.test_path;
                compile_value["test_number"]=q.test_number;

                Json::StyledWriter writer;
                std::string compile_string = writer.write(compile_value);
                // 4.发起http请求，得到结果
                Client cli(m->ip, m->port);
                m->IncLoad();
                if (auto res = cli.Post("/compile_and_run", compile_string, "application/json"))
                {
                    // 5.将结果赋值给*out_json
                    if (res->status == 200)
                    {
                        *out_json = res->body;
                        LOG(INFO) << "请求编译和运行服务成功" << "\n";
                        m->DecLoad();
                        break;
                    }
                    m->DecLoad();
                }
                else
                {
                    // 请求失败
                    LOG(INFO) << " 当前请求的主机id: " << id << " 详情: " << m->ip << ":" << m->port << " 可能已经离线" << "\n";
                    // 这里没必要减少负载，因为下线负载会清零,m->DecLoad();
                    _load_balance.OfflineMachine(id);
                    _load_balance.ShowMachines(); // 调试
                }
            }
        }
    };
}
