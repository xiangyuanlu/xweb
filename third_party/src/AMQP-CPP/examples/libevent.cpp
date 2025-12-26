/**
 *  Libevent.cpp
 *
 *  Test program to check AMQP functionality based on Libevent
 *
 *  @author Brent Dimmig <brentdimmig@gmail.com>
 */

/**
 *  Dependencies
 */
#include <event2/event.h>
#include <thread>
#include <amqpcpp.h>
#include <amqpcpp/libevent.h>
#include <chrono>

using namespace AMQP;
using namespace std;

/**
 *  Main program
 *  @return int
 */
int main()
{
    // access to the event loop
    auto evbase = event_base_new();

    // handler for libevent
    AMQP::LibEventHandler handler(evbase);

    // make a connection
    AMQP::TcpConnection connection(&handler, AMQP::Address("amqp://guest:guest@localhost/"));
    //AMQP::TcpConnection connection(&handler, AMQP::Address("amqp://localhost/"));


    AMQP::TcpChannel channel(&connection);

    std::string qname;
    channel.declareExchange("my-test",AMQP::ExchangeType::fanout);
    channel.declareQueue("my-queue");
    channel.bindQueue("my-test","my-queue","route-key");

    // report the name of the temporary queue
    AMQP::TcpChannel channel1(&connection);
    channel1.bindQueue("my-test","my-queue","route-key");

    
    channel1.consume("my-queue").onSuccess([]{cout<<"sucess"<<endl;}).
        onMessage([&channel1](const Message  &message,uint64_t deliveryTag,bool redelivered){
            channel1.ack(deliveryTag);
            cout<<"recv message:"<<message.body()<<" deliveryTag:"<<deliveryTag<<endl;
        });

    thread a([&]{
        while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        cout<<"publish message"<<endl;
        channel.publish("my-test","route-key","shenglan");
        }
    });


/*
    // we need a channel too
    AMQP::TcpChannel channel(&connection);

    // create a temporary queue
    channel.declareQueue(AMQP::exclusive).onSuccess([&connection](const std::string &name, uint32_t messagecount, uint32_t consumercount) {

        // report the name of the temporary queue
        std::cout << "declared queue " << name << std::endl;

        // now we can close the connection
        connection.close();
    });

*/
    // run the loop
    event_base_dispatch(evbase);

    event_base_free(evbase);

    // done
    return 0;
}

