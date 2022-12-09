#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <memory>
#include <iostream>
using namespace std;

class A {
public:
    A(){}
    void print() {
        cout<<"it is a"<<endl;
    }
};

int main(int argc, char **argv) {
    shared_ptr<A> a = make_shared<A>();
    a->print();
    return 1;
}
