#pragma once

#include "compiler.hpp"
#include "runner.hpp"

#include <sstream>
#include <jsoncpp/json/json.h>
#include <signal.h>

namespace ns_compile_and_run
{
    using namespace ns_compiler;
    using namespace ns_runner;
    class CompileAndRun
    {
    public:
        static void RemoveTempFile(std::string &file_name)
        {
            // 清理文件的个数是不确定的，但是可能要清理的文件是明确的
            std::string _src = PathUtil::Src(file_name);
            if (FileUtil::IsFileExists(_src))
            {
                unlink(_src.c_str());
            }
            std::string _compiler_error = PathUtil::CompilerError(file_name);
            if (FileUtil::IsFileExists(_compiler_error))
            {
                unlink(_compiler_error.c_str());
            }
            std::string _execute = PathUtil::Exe(file_name);
            if (FileUtil::IsFileExists(_execute))
            {
                unlink(_execute.c_str());
            }
            std::string _stdin = PathUtil::Stdin(file_name);
            if (FileUtil::IsFileExists(_stdin))
            {
                unlink(_stdin.c_str());
            }
            std::string _stdout = PathUtil::Stdout(file_name);
            if (FileUtil::IsFileExists(_stdout))
            {
                unlink(_stdout.c_str());
            }
            std::string _stderr = PathUtil::Stderr(file_name);
            if (FileUtil::IsFileExists(_stderr))
            {
                unlink(_stderr.c_str());
            }
        }
        // 返回信号对应的描述,如果还有其他信号，可以继续补充
        static std::string SignoToDesc(int signo)
        {
            std::string desc;
            switch (signo)
            {
            case SIGABRT: // 6
                desc = "内存超过范围";
                break;
            case SIGXCPU: // 24
                desc = "CPU使用超时";
                break;
            case SIGFPE: // 8
                desc = "浮点数溢出";
                break;
            default:
                desc = "未知" + std::to_string(signo);
                break;
            }
            return desc;
        }
        // 返回错误码对应的一系列数据的序列化数据
        static std::string CodeToDesc(int code, std::string &file_name)
        {
            Json::Value out_value;
            out_value["status"] = code;
            std::string _compile;
            std::string _stdout;
            std::string _stderr;

            switch (code)
            {
            case -1: // 代码为空
                out_value["reason"] = "提交的代码是空";
                break;
            case -2: // 未知错误
                out_value["reason"] = "未知错误";
                break;
            case -3: // 代码编译的时候发生了错误

                FileUtil::ReadFile(PathUtil::CompilerError(file_name), &_compile, true);
                out_value["reason"] = _compile;
                break;
            case 0: // 运行成功
                out_value["reason"] = "编译运行成功";

                FileUtil::ReadFile(PathUtil::Stdout(file_name), &_stdout, true);
                out_value["stdout"] = _stdout;

                FileUtil::ReadFile(PathUtil::Stderr(file_name), &_stderr, true);
                out_value["stderr"] = _stderr;
                break;
            default: // 程序运行异常或者崩溃了
                out_value["reason"] = SignoToDesc(code);
                break;
            }

            // 序列化
            Json::StyledWriter writer;
            return writer.write(out_value);
        }

        // 输入：code-用户提交的代码，input-用户给自己提交的代码对应的输入，这里暂且不做处理，后期可扩展;
        // cpu_limit-时间要求，单位s；mem_limit-空间要求，单位KB。
        // 输出：
        // 必填：status-状态码，reason-状态码对应的解释
        // 选填：stdout-程序运行完的结果，stderr-程序运行完的错误信息
        static void Start(const std::string &in_json, std::string *out_json)
        {
            // 解析 JSON 字符串
            Json::Value in_value;
            std::stringstream ss(in_json);         // 将字符串转换为字符串流
            Json::CharReaderBuilder readerBuilder; // 创建CharReaderBuilder对象
            std::string errors;                    // 用于存储错误信息

            // 使用 parseFromStream 从流中读取并解析 JSON 数据
            bool parsingSuccessful = Json::parseFromStream(readerBuilder, ss, &in_value, &errors);

            // 访问 JSON 数据
            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();
            std::string file_name = in_value["file_name"].asString();

            Json::Value out_value;
            int result_code = 0;

            if (code.size() == 0)
            {
                *out_json = CodeToDesc(-1, file_name);
                return;
            }

            if (!FileUtil::IsFileExists(PathUtil::Exe(file_name)))
            {
                // 形成临时src文件
                if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
                {
                    // 形成失败
                    *out_json = CodeToDesc(-2, file_name);
                    return;
                }
                // 编译
                if (!Compiler::Compile(file_name))
                {
                    // 编译失败
                    *out_json = CodeToDesc(-3, file_name);
                    return;
                }
            }
            // 运行
            result_code = Runner::Run(file_name, cpu_limit, mem_limit, input);
            if (result_code < 0)
            {
                *out_json = CodeToDesc(-2, file_name);
                return;
            }
            else if (result_code > 0)
            {
                // 程序运行异常或者崩溃了
                *out_json = CodeToDesc(result_code, file_name);
                return;
            }
            else
            {
                // 运行成功
                *out_json = CodeToDesc(0, file_name);
                return;
            }
        }
        static void PreStart(std::string &in_json, std::string *out_json)
        {
            // 解析 JSON 字符串
            Json::Value in_value;
            std::stringstream ss(in_json);         // 将字符串转换为字符串流
            Json::CharReaderBuilder readerBuilder; // 创建CharReaderBuilder对象
            std::string errors;                    // 用于存储错误信息
            Json::StyledWriter writer;
            // 使用 parseFromStream 从流中读取并解析 JSON 数据
            bool parsingSuccessful = Json::parseFromStream(readerBuilder, ss, &in_value, &errors);

            int test_number = in_value["test_number"].asInt();
            std::string test_path = in_value["test_path"].asString();

            // 形成唯一文件名，注意只是文件名，下面写入需要完整的文件路径，所以是用函数包着
            std::string file_name = FileUtil::UniqFileName();
            in_value["file_name"] = file_name;
            if (test_number == 1)
            {
                // 多解题，后续再说
            }
            else
            {
                // 纯粹的文本校验
                std::string out;
                std::string in;
                for (int i = 1; i <= test_number; i++)
                {
                    // 获取测试用例
                    std::string in_path = test_path + std::to_string(i) + ".in";
                    FileUtil::ReadFile(in_path, &in, true);
                    std::string out_path = test_path + std::to_string(i) + ".out";
                    FileUtil::ReadFile(out_path, &out, true);

                    in_value["input"] = in;

                    in_json = writer.write(in_value);

                    // 获取本次测试用例的结果
                    std::string test_json;
                    Start(in_json, &test_json);

                    // 解析 JSON 字符串
                    Json::Value test_value;
                    std::stringstream s2(test_json); // 将字符串转换为字符串流
                    // 使用 parseFromStream 从流中读取并解析 JSON 数据
                    bool parsingSuccessful = Json::parseFromStream(readerBuilder, s2, &test_value, &errors);

                    // 校验结果
                    int status = test_value["status"].asInt();
                    std::string error = test_value.isMember("stderr") ? test_value["stderr"].asString() : "";
                    if (status == 0 && test_value.isMember("stderr") && error.size() == 0)
                    {
                        // 编译正确，运行无异常
                        std::string _out = test_value["stdout"].asString();
                        if (_out != out)
                        {
                            test_value["stdout"] = "预期输出: " + out + "你的输出" + _out + " 用例不通过";

                            *out_json = writer.write(test_value);

                            Json::Value Remove;
                            Remove["file_name"] = file_name;
                            std::string remove_string = writer.write(Remove);
                            // 结束判题，删除临时文件
                            RemoveTempFile(file_name);
                            break;
                        }
                        if (i == test_number && _out == out)
                        {
                            test_value["stdout"] = "所有测试用例通过";

                            *out_json = writer.write(test_value);

                            Json::Value Remove;
                            Remove["file_name"] = file_name;
                            std::string remove_string = writer.write(Remove);
                            // 结束判题，删除临时文件
                            RemoveTempFile(file_name);
                            break;
                        }
                    }
                    else
                    {
                        // 编译错误或者有运行错误的，都直接传
                        *out_json = writer.write(test_value);

                        Json::Value Remove;
                        Remove["file_name"] = file_name;
                        std::string remove_string = writer.write(Remove);
                        // 结束判题，删除临时文件
                        RemoveTempFile(file_name);
                        break;
                    }
                }
                LOG(INFO) << "测试完成" << "\n";
            }
        }
    };
}
