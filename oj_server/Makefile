oj_server:oj_server.cc
	g++ -o $@ $^ -std=c++17 -ljsoncpp -lpthread -lctemplate -lmysqlclient

.PHONY:clean
clean:
	@rm -f oj_server
