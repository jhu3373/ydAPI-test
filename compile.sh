g++ -g -std=c++11 -I/usr/local/include/yd -L/usr/local/lib64/yd -l:yd.so -o test test.cpp -m64 -Wall -lpthread -lspdlog -lrt -ldl -Wl,-rpath,/usr/local/lib64/yd 
#g++ -g -std=c++11 -o test test.cpp -m64 -Wall -lpthread -lrt -ldl -Wl,-rpath,. -L. -l:yd.so
