
#include <amqpcpp.h>
#include <thread>
#include <amqpcpp/libhandy.h>
#include <chrono>
#include <atomic>

using namespace AMQP;
using namespace handy;
using namespace std;

int main()
{


    /*
    std::atomic<int> b(5); 

    int d=5;
    if(b.compare_exchange_strong(d,b.load())){
        b =0;
        std::cout<<b<<std::endl;
        return 0;
    }
    std::cout<<"bbb:"<<b<<std::endl;
    std::cout<<"ccc:"<<d<<std::endl;
    */
    // access to the event loop
    EventBase base;
    // handler for libev
    LibHandyHandler handler(&base,[](TcpConnection *con){
        std::cout<<"con fd:"<<con->fileno()<<std::endl;
    });
    // make a connection
    AMQP::TcpConnection connection(&handler, AMQP::Address("amqp://guest:guest@localhost/"));
    AMQP::TcpConnection connection1(&handler, AMQP::Address("amqp://guest:guest@localhost/"));
    
    // we need a channel too
    AMQP::TcpChannel channel(&connection);

    std::string qname;
    channel.declareExchange("my-test",AMQP::ExchangeType::fanout);
    channel.declareQueue("my-queue");
    //channel.bindQueue("my-test","my-queue","route-key");

    // report the name of the temporary queue
    AMQP::TcpChannel channel1(&connection);
    channel1.bindQueue("my-test","my-queue","route-key");

    
    channel1.consume("my-queue").onSuccess([]{cout<<"sucess"<<endl;}).
        onMessage([&channel1](const Message  &message,uint64_t deliveryTag,bool redelivered){
            channel1.ack(deliveryTag);
            cout<<"recv message: "<<message.body()<<"     deliveryTag:"<<deliveryTag<<endl;
        });

    thread a([&]{
        while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        //cout<<"publish message"<<endl;
        channel.publish("my-test","route-key","shenglan");
        }
    });
            
    base.loop();
    return 0;
}

