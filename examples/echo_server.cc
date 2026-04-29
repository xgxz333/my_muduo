#include <string>
#include <functional>

#include "TcpServer.h"
#include "Logger.h"
#include "EventLoop.h"
#include "TcpConnection.h"
#include "Buffer.h"
#include "Timestamp.h"

using namespace my_muduo;

// 业务层服务器
class EchoServer
{
public:
    EchoServer(EventLoop *loop,
               const InetAddress &addr,
               const std::string &name)
        : server_(loop, addr, name), loop_(loop)
    {
        // 1. 注册连接/断开回调
        server_.setConnectionCallback(
            std::bind(&EchoServer::onConnection, this, std::placeholders::_1));

        // 2. 注册读写消息回调
        server_.setMessageCallback(
            std::bind(&EchoServer::onMessage, this,
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

        // 3. 设置合适的线程池数量 (比如设置为 3 个 SubLoop)
        server_.setThreadNum(3);
    }

    // 启动服务器
    void start()
    {
        server_.start();
    }

private:
    // 连接建立或者断开的回调
    void onConnection(const TcpConnectionPtr &conn)
    {
        if (conn->connected())
        {
            LOG_INFO("Connection UP : %s\n", conn->peerAddress().toIpPort().c_str());
        }
        else
        {
            LOG_INFO("Connection DOWN : %s\n", conn->peerAddress().toIpPort().c_str());
        }
    }

    // 可读写事件回调
    void onMessage(const TcpConnectionPtr &conn,
                   Buffer *buf,
                   Timestamp time)
    {
        // 把 Buffer 里的数据全部转成字符串读取出来
        std::string msg = buf->retrieveAllAsString();
        LOG_INFO("EchoServer received %d bytes at %s\n", (int)msg.size(), time.toString().c_str());
        
        // 核心逻辑：把收到的消息原封不动地发回给客户端
        conn->send(msg); 
    }

    EventLoop *loop_;
    TcpServer server_;
};

int main()
{
    LOG_INFO("EchoServer is starting...\n");

    // 1. 创建大堂经理 (MainLoop)
    EventLoop loop;

    // 2. 绑定本机的 8000 端口
    InetAddress addr(8000);

    // 3. 实例化 EchoServer
    EchoServer server(&loop, addr, "EchoServer-01");

    // 4. 启动服务器 (此时开始监听新连接，分配线程池)
    server.start();

    // 5. 开启事件循环 (MainLoop 开始阻塞在 epoll_wait)
    loop.loop();

    return 0;
}