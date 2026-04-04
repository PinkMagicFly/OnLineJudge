#include<iostream>
#include<signal.h>
#include"../comm/httplib.h"
#include"./oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control*ctrl_p=nullptr;

void Recovery(int signo)
{
    //当运维把所有后端服务都起来后，发送特定信号给oj_server，然后再统一上线
    ctrl_p->RecoveryMachine();
}

int main(){
    signal(SIGQUIT,Recovery);
    //用户请求的服务路由功能
    Server svr;
    Control ctrl;
    ctrl_p=&ctrl;
    //获取所有的题目列表
    svr.Get("/all_questions",[&ctrl](const Request&req,Response&resp){
        //返回包含所有题目的html网页
        std::string html;
        ctrl.AllQuestions(&html);
        resp.set_content(html,"text/html;charset=utf-8");
    });

    //用户根据题目编号，获取题目的内容
    //R"()"，原始字符串raw string，保持字符串内容的原貌，不做相关的转义。
    svr.Get(R"(/question/(\d+))",[&ctrl](const Request&req,Response&resp){
        std::string number=req.matches[1];
        std::string html;
        ctrl.OneQuestion(number,&html);
        resp.set_content(html,"text/html;charset=utf-8");
    });

    svr.Post(R"(/judge/(\d+))",[&ctrl](const Request&req,Response&resp){
        std::string number=req.matches[1];
        std::string result_json;
        ctrl.Judge(number,req.body,&result_json);
        resp.set_content(result_json,"application/json;charset=utf-8");
        //resp.set_content("指定题目进行判题："+number,"text/plain;charset=utf-8");
    });

    svr.set_base_dir("./wwwroot");
    svr.listen("0.0.0.0",8888);
    return 0;
}
