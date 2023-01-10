#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "MQTTAsync.h"
#if !defined(WIN32)
#include <unistd.h>
#else
#include <windows.h>
#endif

#define NUM_THREADS 2
#define ADDRESS     "tcp://192.168.2.241:1883" //更改此处地址
#define CLIENTID    "aaabbbccc_pub" //更改此处客户端ID
#define SUB_CLIENTID    "aaabbbccc_sub" //更改此处客户端ID
#define TOPIC       "/register/response"  //更改发送的话题
//#define SUB_TOPIC   "/bizmod.UpSide/PushValue/"
#define SUB_TOPIC   "/bizmod.UpSide/PushResource/#"
#define PAYLOAD     "Hello Man, Can you see me ?!" //
#define QOS         1
#define TIMEOUT     10000L
#define USERNAME    "register"
#define PASSWORD    ""
#define DISCONNECT  "out"

int CONNECT = 1;
int g_iIndex = 0;
void onConnected(void* context, char* cause){
    printf("\n onConnected\n");
}
void onSuccess(void* context, MQTTAsync_successData* response){
    printf("onSuccess\n");
}
void onFailure(void* context,  MQTTAsync_failureData* response){
    printf("onFailure\n");
}

int msgarrvd(void *context, char *topicName, int topicLen, MQTTAsync_message *message)
{
    int i;
    char* payloadptr;

    printf("Message arrived\n");
    printf("     topic: %s\n", topicName);
    printf("   message: ");

    payloadptr = (char*)message->payload;
    if(strcmp(payloadptr, DISCONNECT) == 0){
        printf(" \n out!!");
        CONNECT = 0;
    }

    for(i=0; i<message->payloadlen; i++)
    {
        putchar(*payloadptr++);
    }
    printf("\n");

    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}

void connlost(void *context, char *cause)
{
    printf("\nConnection lost\n");
    printf("     cause: %s\n", cause);
}

void *subClient(void *threadid){
//    long tid;
//    tid = (long)threadid;
//    printf("Hello World! It's me, thread #%ld!\n", tid);
//
//    MQTTAsync client;
//    MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
//    int rc;
//    int ch;
//
//    MQTTAsync_create(&client, ADDRESS, SUB_CLIENTID,
//                      MQTTASYNC_PERSISTENCE_NONE, NULL);
//    conn_opts.keepAliveInterval = 20;
//    conn_opts.cleansession = 1;
//    conn_opts.username = USERNAME;
//    conn_opts.password = PASSWORD;
//
//    MQTTAsync_setCallbacks(client, NULL, connlost, msgarrvd, delivered);
//
//    if ((rc = MQTTAsync_connect(client, &conn_opts)) != MQTTASYNC_SUCCESS)
//    {
//        printf("Failed to connect, return code %d\n", rc);
//        exit(EXIT_FAILURE);
//    }
//    printf("Subscribing to topic %s\nfor client %s using QoS%d\n\n"
//           "Press Q<Enter> to quit\n\n", SUB_TOPIC, CLIENTID, QOS);
//    MQTTAsync_subscribe(client, SUB_TOPIC, QOS);
//
//    do
//    {
//        ch = getchar();
//    } while(ch!='Q' && ch != 'q');
//
//    MQTTAsync_unsubscribe(client, SUB_TOPIC);
//    MQTTAsync_disconnect(client, 10000);
//    MQTTAsync_destroy(&client);
//
//    pthread_exit(NULL);
}
void *pubClient(void *threadid){
    long tid;
    tid = (long)threadid;
    int count = 0;
    printf("Hello World! It's me, thread #%ld!\n", tid);
    MQTTAsync client;
    MQTTAsync_createOptions create_opts = MQTTAsync_createOptions_initializer;
    create_opts.sendWhileDisconnected = 1;
    MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
    int rc;
    MQTTAsync_createWithOptions(&client, ADDRESS, CLIENTID,
                      MQTTCLIENT_PERSISTENCE_DEFAULT, NULL,&create_opts);
    conn_opts.keepAliveInterval = 1;
    conn_opts.automaticReconnect = 1;
    conn_opts.cleansession = 0;
    conn_opts.username = USERNAME;
    conn_opts.password = PASSWORD;
    conn_opts.onSuccess = onSuccess;
    conn_opts.onFailure = onFailure;
    conn_opts.automaticReconnect = 1;

    MQTTAsync_setCallbacks(client, NULL, connlost, msgarrvd, NULL);
    MQTTAsync_setConnected(client, client, onConnected);
    MQTTAsync_setConnected(client,client,onConnected);
    //使用MQTTAsync_connect将client连接到服务器，使用指定的连接选项。成功则返回MQTTASYNC_SUCCESS
    rc = MQTTAsync_connect(client, &conn_opts);
    printf("MQTTAsync_connect rc=%d\n",rc);

    MQTTAsync_message pubmsg = MQTTAsync_message_initializer;
    MQTTAsync_responseOptions rspOpts = MQTTAsync_responseOptions_initializer;
    string sPayload;
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    while(CONNECT){
        sPayload = std::to_string(g_iIndex++);
        pubmsg.payload = (void *)sPayload.c_str();
        pubmsg.payloadlen = sPayload.size();
        rc = MQTTAsync_sendMessage(client,TOPIC,&pubmsg,&rspOpts);
        printf("publication of %s\n"
               "on topic %s for client with ClientID: %s\n"
               "rc=%d\n",
               sPayload.c_str(), TOPIC, CLIENTID, rc);
        usleep(500000L);
    }

    MQTTAsync_disconnectOptions disOpts = MQTTAsync_disconnectOptions_initializer;
    disOpts.timeout = 1;
    MQTTAsync_disconnect(client, &disOpts);
    MQTTAsync_destroy(&client);
}
int main(int argc, char* argv[])
{
//    putenv("MQTT_C_CLIENT_TRACE=\"./client.log\"");
//    putenv("MQTT_C_CLIENT_TRACE_LEVEL=\"MAXIMUM\"");
    pthread_t threads[NUM_THREADS];
    long t;
//    pthread_create(&threads[0], NULL, subClient, (void *)0);
    pthread_create(&threads[1], NULL, pubClient, (void *)1);
    pthread_exit(NULL);
}
