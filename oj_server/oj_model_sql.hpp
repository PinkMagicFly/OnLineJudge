#pragma once
//MySql版
#include "../comm/log.hpp"
#include "../comm/util.hpp"
#include <mysql/mysql.h>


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

    const std::string oj_questions="oj_questions";
    const std::string host="127.0.0.1";
    const std::string user="oj_client";
    const std::string passwd="ZslOnlineJudge";
    const std::string db="oj";
    const int port=8484;

    class Model
    {
    private:

    public:
        Model()
        {
        }
        //根据sql语句获取数据
        bool QueryMySql(const std::string &sql,std::vector<Question> *out)
        {
            //创建mysql句柄
            MYSQL *my=mysql_init(nullptr);

            //连接数据库
            if(mysql_real_connect(my,host.c_str(),user.c_str(),passwd.c_str(),db.c_str(),port,nullptr,0)==nullptr)
            {
                LOG(FATAL)<<"连接数据库失败!"<<mysql_error(my)<<"\n";
                return false;
            }
            LOG(INFO)<<"连接数据库成功!"<<"\n";

            //保险起见，设置该链接的编码格式
            mysql_set_character_set(my,"utf8mb4");

            //执行sql语句
            if(mysql_query(my,sql.c_str())!=0)
            {
                LOG(WARNING)<<sql<<" execute error!" <<"\n";
                return false;
            }

            //提取结果
            MYSQL_RES *res=mysql_store_result(my);
            //分析结果
            int rows=mysql_num_rows(res);//获得行数量
            int cols=mysql_num_fields(res);//获得列数量

            for(int i=0;i<rows;i++)
            {
                MYSQL_ROW row=mysql_fetch_row(res);
                Question q;
                q.number=row[0];
                q.title=row[1];
                q.star=row[2];
                q.cpu_limit=atoi(row[3]);
                q.mem_limit=atoi(row[4]);
                q.desc=row[5];
                q.test_path=row[6];
                q.test_number=atoi(row[7]);
                out->push_back(q);
            }

            //释放结果空间
            mysql_free_result(res);
            //关闭mysql连接
            mysql_close(my);
            return true;
        }
        // 获得所有题目
        bool GetAllQuestions(std::vector<Question> *out)
        {
            std::string sql="select * from ";
            sql+=oj_questions;
            return QueryMySql(sql,out);
        }
        // 获得指定题目信息
        bool GetOneQuestion(const std::string &number, Question *q)
        {
            bool res=false;
            std::string sql="select * from ";
            sql+=oj_questions;
            sql+=" where number=";
            sql+=number;
            std::vector<Question>result;
            if(QueryMySql(sql,&result))
            {
                if(result.size()==1)
                {
                    *q=result[0];
                    res=true;
                }
            }
            return res;
        }
        ~Model()
        {
        }
    };
}
