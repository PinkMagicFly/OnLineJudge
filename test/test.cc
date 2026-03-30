#include<iostream>
#include<unistd.h>
#include<sys/wait.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<ctemplate/template.h>

int main()
{
    std::string in_html = "./test.html";
    std::string value="生命，在于运动";

    ctemplate::TemplateDictionary root("test");
    root.SetValue("key",value);

    ctemplate::Template*tpl=ctemplate::Template::GetTemplate(in_html,ctemplate::DO_NOT_STRIP);

    std::string out_html;
    tpl->Expand(&out_html,&root);

    std::cout<<out_html<<std::endl;
    return 0;
}