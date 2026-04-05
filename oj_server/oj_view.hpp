#pragma once

#include<iostream>
#include<string>
#include<ctemplate/template.h>

// #include"oj_model_file.hpp"
#include"oj_model_sql.hpp"

namespace ns_view
{
    using namespace ns_model;

    const std::string template_path ="./template_html/";

    class View
    {
    public:
        View(){}
        ~View(){}
    public:
        void AllExpandHtml(const std::vector<Question>&questions,std::string *html)
        {
            //这里只需给出题目编号、标题、难度即可
            //形成路径
            std::string src_html=template_path+"all_questions.html";
            //形成数据字典
            ctemplate::TemplateDictionary root("all_questions");
            for(const auto&q:questions)
            {
                
                ctemplate::TemplateDictionary *sub=root.AddSectionDictionary("question_list");
                sub->SetValue("number",q.number);
                sub->SetValue("title",q.title);
                sub->SetValue("star",q.star);
            }
            //获取被渲染的html
            ctemplate::Template *tpl=ctemplate::Template::GetTemplate(src_html,ctemplate::DO_NOT_STRIP);

            //开始渲染
            tpl->Expand(html,&root);
        }

        void OneExpandHtml(const Question &q,std::string *html)
        {
            //形成路径
            std::string src_html=template_path+"one_question.html";
            //形成数据字典
            ctemplate::TemplateDictionary root("one_question");
            root.SetValue("number",q.number);
            root.SetValue("title",q.title);
            root.SetValue("star",q.star);
            root.SetValue("cpu_limit",std::to_string(q.cpu_limit));
            root.SetValue("mem_limit",std::to_string(q.mem_limit));
            root.SetValue("desc",q.desc);

            //获取被渲染的html
            ctemplate::Template *tpl=ctemplate::Template::GetTemplate(src_html,ctemplate::DO_NOT_STRIP);

            //开始渲染
            tpl->Expand(html,&root);
        }
    };
}
