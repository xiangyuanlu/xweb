
#pragma once

/**
 *  Dependencies
 */
#include "handy/handy.h" 
#include "amqpcpp/linux_tcp.h"
#include <iostream>
#include <functional>

/**
 *  Set up namespace
 */
namespace AMQP {

typedef std::function<void(TcpConnection *)> closeConnection;
//连接成功的回调
typedef std::function<void(TcpConnection *)> funcConnectiond;
//连接失败的回调
typedef std::function<void(TcpConnection *,const char*)> funcErrored;

class LibHandyHandler : public TcpHandler
{
private:
    class Watcher
    {
    public:
        handy::EventBase *_loop;
        handy::Channel  *_channel;
        TcpConnection *conn_;
        handy::TimerId id_;

        Watcher(handy::EventBase *loop, TcpConnection *connection, int fd, int events) : _loop(loop),
            conn_(connection)
        {
            //std::cout<<"events:"<<events<<" fd:"<<fd<<std::endl;
            int amqp_flags = 0;
            if (events & AMQP::readable)
                amqp_flags |= handy::kReadEvent;
            if (events & AMQP::writable)
                amqp_flags |= handy::kWriteEvent;
            _channel = new handy::Channel(loop,fd,amqp_flags);
            _channel->onRead([=] {connection->process(fd,AMQP::readable);});
            _channel->onWrite([=] {connection->process(fd,AMQP::writable);});
            id_ = _loop->runAfter(1000*20,[this]{
                    //std::cout<<"send heartbeat fd:"<<this->conn_->fileno()<<std::endl;
                    this->conn_->heartbeat();
                },1000*20);
        }

        void events(int events)
        {
            //std::cout<<"event:"<<events<<std::endl;
            bool read=false;
            bool write=false;
            if (events & AMQP::readable){
                read = true;
            }
            if (events & AMQP::writable)
                write = true;
            _channel->enableReadWrite(read,write);
        }

        Watcher(Watcher &&that) = delete;
        Watcher(const Watcher &that) = delete;

        ~Watcher(){
            delete _channel;
            _loop->cancel(id_);
        }
    };

    //确定心跳时间
    uint16_t onNegotiate(TcpConnection *connection, uint16_t interval)
    {
        return interval_;
    }

    void onReady(TcpConnection *connection){
        if(funcConned_){
            funcConned_(connection);
        }
    }
    void onError(TcpConnection *connection, const char *message){
        if(funcErrored_){
            funcErrored_(connection,message);
        }
    }

    void onClosed(TcpConnection *connection) 
    {
        if(closeConn_ && !connection){
            closeConn_(connection);
        }
        _watchers.erase(connection->fileno());
    }

    /**
     *  Method that is called by AMQP-CPP to register a filedescriptor for readability or writability
     *  @param  connection  The TCP connection object that is reporting
     *  @param  fd          The filedescriptor to be monitored
     *  @param  flags       Should the object be monitored for readability or writability?
     */
    virtual void monitor(TcpConnection *connection, int fd, int flags) override
    {
        auto iter = _watchers.find(fd);
        if (iter == _watchers.end())
        {
            if (flags == 0) return;
            _watchers[fd] = std::unique_ptr<Watcher>(new Watcher(_loop, connection, fd, flags));
        }
        else if(flags!=0)
        {
            iter->second->events(flags);
        }
    }

    handy::EventBase *_loop;
    closeConnection   closeConn_;
    funcConnectiond   funcConned_;
    funcErrored       funcErrored_;
    uint16_t interval_;
    std::map<int,std::unique_ptr<Watcher>> _watchers;
public:
    LibHandyHandler(handy::EventBase *loop,closeConnection close,
            funcConnectiond func,funcErrored error
            ,uint16_t interval=20) : _loop(loop),
            closeConn_(close),
            funcConned_(func),
            funcErrored_(error){
    }
    virtual ~LibHandyHandler() = default;
};

/**
 *  End of namespace
 */
}
