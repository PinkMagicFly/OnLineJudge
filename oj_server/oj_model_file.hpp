#pragma once
//文件版
#include "../comm/log.hpp"
#include "../comm/util.hpp"

#include <iostream>
#include <string>
#include <assert.h>
#include <vector>
#include <unordered_map>
#include <dirent.h>
#include <sys/stat.h>
#include <fstream>

// 根据题目list文件，加载所有的题目信息到内存中
// model:主要用来和数据进行交互,对外提供访问数据的接口

namespace ns_model
{
    using namespace ns_log;
    using namespace ns_util;

    struct Question
    {
        std::string number;    // 题目编号
        std::string title;     // 题目标题
        std::string star;      // 难度: 简单 中等 困难
        int cpu_limit;         // 题目的时间要求(S)
        int mem_limit;         // 题目的空间要求(KB)
        std::string desc;      // 题目的描述
        std::string test_path; // 题目的测试用例的路径
        int test_number;       // 为1，表示题目是多解，需要运行test_path目录下的test.cpp。大于100，表示测试用例的数量
    };

    const std::string questions_list = "./questions/questions.list";
    const std::string questions_path = "./questions/";

    class Model
    {
    private:
        // 题目集合
        std::unordered_map<std::string, Question> questions;

    public:
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }
        bool LoadQuestionList(const std::string &question_list)
        {
            // 加载配置文件:questions/questions_list+题目编号文件
            std::ifstream in(question_list);
            if (!in.is_open())
            {
                LOG(FATAL)<<"加载题目失败，请检查是否存在题库文件"<<"\n";
                return false;
            }

            std::string line;
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, " ");
                // 1 Middle of the Contest 简单 1 262144
                if (tokens.size() != 5)
                {
                    LOG(WARNING)<<"加载部分题目失败，请检查文件格式"<<"\n";
                    continue;
                }
                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = std::stoi(tokens[3]);
                q.mem_limit = std::stoi(tokens[4]);

                std::string question_number_path = questions_path;
                question_number_path += q.number;
                question_number_path += "/";

                FileUtil::ReadFile(question_number_path + "desc.txt", &q.desc, true);
                q.test_path = question_number_path+"tests/";

                //计算目录下有多少文件
                int cnt = 0;
                DIR *dir = opendir(q.test_path.c_str());
                if (dir != nullptr)
                {
                    struct dirent *entry = nullptr;
                    while ((entry = readdir(dir)) != nullptr)
                    {
                        std::string name = entry->d_name;
                        if (name == "." || name == ".."||name.size() >= 4 && name.substr(name.size() - 4) == ".out")
                        {
                            continue;
                        }

                        std::string full_path = q.test_path + name;
                        struct stat st;
                        if (stat(full_path.c_str(), &st) == 0 && S_ISREG(st.st_mode))
                        {
                            cnt++;
                        }
                    }
                    closedir(dir);
                }
                q.test_number = cnt;
                questions.insert({q.number,q});
            }
            LOG(INFO)<<"加载题库成功"<<"\n";

            in.close();
            return true;
        }
        // 获得所有题目
        bool GetAllQuestions(std::vector<Question> *out)
        {
            if (questions.size() == 0)
            {
                LOG(ERROR)<<"用户获取题库失败"<<"\n";
                return false;
            }
            for (const auto &q : questions)
            {
                // first:key, second: value
                out->push_back(q.second);
            }
            return true;
        }
        // 获得指定题目信息
        bool GetOneQuestion(const std::string &number, Question *q)
        {
            const auto &iter = questions.find(number);
            if (iter == questions.end())
            {
                LOG(ERROR)<<"用户获取题目失败,题目编号："<<number<<"\n";
                return false;
            }
            (*q) = iter->second;
            return true;
        }
        ~Model()
        {
        }
    };
}
