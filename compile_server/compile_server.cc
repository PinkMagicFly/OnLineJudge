#include "compile_run.hpp"
#include "../comm/httplib.h"

using namespace ns_compile_and_run;
using namespace httplib;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    // 通过http让client给我们上传一个json string
    Server svr;

    svr.Get("/hello", [](const Request &req, Response &resp)
            {
        //基本测试
        resp.set_content("hello 世界","text/plain;charset=utf-8"); });

    svr.Post("/compile_and_run", [](const Request &req, Response &resp)
             {
        //post方式提交的内容里，我们需要的json串就是body里的内容
        std::string in_json=req.body;
        std::string out_json;
        if(!in_json.empty())
        {
            // 访问 JSON 数据
            CompileAndRun::PreStart(in_json,&out_json);
            resp.set_content(out_json,"application/json;charset=utf-8");
        } });
    svr.listen("0.0.0.0", atoi(argv[1]));
    return 0;
}