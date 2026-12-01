#include "httplib.h"

int main() {
    httplib::Server server;

    server.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("<h1>CatMap is alive</h1>", "text/html");
        });

    server.listen("0.0.0.0", 8080);
}