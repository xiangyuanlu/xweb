#include <stdio.h>
#include "ELuna.h"
#include <iostream>
#include "arifmetic.h"


using namespace std;
//define a class
class CPPClass
{
public:
	CPPClass(const char* name): m_name(name){
		printf("%s %p Constructor!\n", name, this);
	}
	~CPPClass(){
		printf("%s %p Destructor!\n", m_name, this);
	}

	//define method
	void cppPrint(const char* word) {
		printf("%s: %s\n", m_name, word);
	}

	int cppSum(int a, int b){
		return a + b;
	}

	void print() {
		printf("%s: %p\n", m_name, this);
	}

	CPPClass& createRef(CPPClass& p) {
		printf("%s %s %p %p createRef!\n", m_name, p.m_name, &p, this);
		p.m_name = "ref";
		return p;
	} 
private:
	const char* m_name;
};

//define function
void cppPrint(char* str) {
	printf("cppPrint: %s\n", str);
}

int cppSum(int a, int b){
	return a + b;
}

CPPClass* testnil(CPPClass* c)
{
    printf("CPPClass c: %p\n", c);
    return nullptr;
}

void testCPP(lua_State* L) {
	//register a class and it's constructor. indicate all constructor's param type
	ELuna::registerClass<CPPClass>(L, "CPPClass", ELuna::constructor<CPPClass, const char* >);
	//register a method
	ELuna::registerMethod<CPPClass>(L, "cppPrint", &CPPClass::cppPrint);
	ELuna::registerMethod<CPPClass>(L, "cppSum", &CPPClass::cppSum);
	ELuna::registerMethod<CPPClass, CPPClass&>(L, "createRef", &CPPClass::createRef);
	ELuna::registerMethod<CPPClass>(L, "print", &CPPClass::print);

	//register a function
	ELuna::registerFunction(L, "cppPrint", cppPrint);
	ELuna::registerFunction(L, "cppSum", cppSum);
    ELuna::registerFunction(L, "testnil", testnil);
}
lua_State *L;


template<typename T,typename ...Args>
T testArgs(Args&&... args){
    ELuna::LuaFunction<T> luaSay(L,"showMessage");
    return luaSay(std::forward<Args>(args)...);
}

void testLua(lua_State* L) {
	//new a LuaFunction object to bind lua function. indicate return value type
	/*
	ELuna::LuaFunction<void> luaPrint(L, "luaPrint");
	ELuna::LuaFunction<int> luaSum(L, "luaSum");

	//run Luafunction's () to call lua function
	luaPrint("hello world");
	printf("luaSum: %d\n", luaSum(1,2));

	//register a lua table
	ELuna::LuaTable luaTable(L, "luaTable");
	//set table's key and value
	luaTable.set(2, "world");
	printf("LuaTable: %s %s\n", luaTable.get<int, char*>(1), luaTable.get<int, char*>(2));
	 */


	/*
 	Arifmetic ari("4+6+6/2");
 	if(ari.CheckforCorrect() && ari.WorkwithStack()){
 	    std::cout<<"ari value:"<<ari.Result()<<std::endl;
 	}
	 */

	if(ELuna::loadLuaString(L,R"(function luaCommFunc0(p1,p2)  return p1+10+p2+89 end)")){
	    ELuna::LuaSingaFunction<int> f(L,"luaCommFunc0");
	    f.pushArg(7);
	    f.pushArg(2);
        std::cout<<f()<<std::endl;
	}
}

const char *fileName = "../sample/sample.lua";

int main()
{
	L = ELuna::openLua();

	testCPP(L);

	ELuna::doFile(L, fileName);

	testLua(L);
	ELuna::closeLua(L);

	getchar();

	return 0;
}

