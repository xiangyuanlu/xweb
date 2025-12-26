#pragma once

class Pipe {
public:
    enum CloseMode /// used by close()
    {
        CLOSE_READ = 0x01, /// Close reading end of pipe.
        CLOSE_WRITE = 0x02, /// Close writing end of pipe.
        CLOSE_BOTH = 0x03  /// Close both ends of pipe.
    };

    Pipe();

    ~Pipe();

    int writeBytes(const void *buffer, int length);

    int readBytes(void *buffer, int length);

    int readHandle() const;

    int writeHandle() const;

    void closeRead();

    void closeWrite();

    void close(CloseMode mode = CLOSE_BOTH);

private:
    int _readfd;
    int _writefd;
};
