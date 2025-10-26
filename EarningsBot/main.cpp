#define NOMINMAX

#include <app_client.hpp>
#include <iostream>
#include <thread>

inline void establish_api_connection(AppClient& client) {

    int max_attempts = 5;
    int sleep_time = 3;

    int attempt = 0;

    while (!client.isConnected()) {
        ++attempt;

        if( attempt >= max_attempts) {
            std::cerr << "Failed to connect after: " << max_attempts << " times!!\n" << std::flush;
            break;
        }

        std::cerr << "Attempting to connect: " << attempt << " of " << max_attempts << "...\n" << std::flush;

        client.connect();

        std::this_thread::sleep_for(std::chrono::seconds(sleep_time));

    }
}

int main() {

    while(true){

        AppClient client;

        establish_api_connection(client);

        while(client.isConnected()){
            client.processMessages();
        }
    }

}
