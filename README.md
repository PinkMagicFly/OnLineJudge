# 负载均衡式在线oj

#### 介绍
负载均衡式的在线oj

#### 软件架构
项目核心3个模块：
1.comm：公共模块
2.complie_server：编译与运行模块
3.oj_server：获取题目列表，查看题目编写界面，负载均衡，其他功能etc

整个OJ，是以一个oj_server，多个complie_server再加上文件/mysql为架构。

客户端向oj_server发送请求，假如是获取题目列表，查看题目编写界面的请求，由oj_server从文件/mysql里调取数据
配合前端页面响应给客户端。而运行代码的请求，则由oj_server根据负载均衡，选择一个complie_server来负责，结果依旧由oj_server反馈给客户端。总的设计模式是CS模式（或者说BS模式，因为这里客户端是指浏览器）



