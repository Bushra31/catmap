#include "httplib.h"
#include "Store.h"
#include <iostream>

int main() {
    Store store;
    store.start();
    std::cout << "Replayed " << store.linesReplayed() << " events from data/events.log\n";

    httplib::Server server;
    server.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("<h1>CatMap is alive</h1>", "text/html");
        });

    std::cout << "CatMap is running at http://localhost:8080\n";
    server.listen("0.0.0.0", 8080);
}