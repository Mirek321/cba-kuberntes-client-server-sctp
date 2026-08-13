#pragma once

class Session
{
public:
    explicit Session(int socket);
    ~Session();

    void run();

private:
    int socket_;
};
