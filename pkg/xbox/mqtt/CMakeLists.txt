set(TARGET_NAME mqtt)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")

target_sources(${TARGET_NAME} PRIVATE
        "src/Base64.c"
        "src/Clients.c"
        "src/Heap.c"
        "src/LinkedList.c"
        "src/Log.c"
        "src/Messages.c"
        "src/MQTTAsync.c"
        "src/MQTTPacket.c"
        "src/MQTTPacketOut.c"
        "src/MQTTPersistence.c"
        "src/MQTTPersistenceDefault.c"
        "src/MQTTProperties.c"
        "src/MQTTProtocolClient.c"
        "src/MQTTProtocolOut.c"
        "src/MQTTReasonCodes.c"
        "src/OsWrapper.c"
        "src/SHA1.c"
        "src/Socket.c"
        "src/SocketBuffer.c"
        "src/SSLSocket.c"
        "src/StackTrace.c"
        "src/Thread.c"
        "src/Tree.c"
        "src/utf-8.c"
        "src/WebSocket.c"

        )
