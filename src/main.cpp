#include "httplib.h"
#include "inja.hpp"
#include "nlohmann/json.hpp"
#include "Store.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// the whole file as a string, or "" if it isn't there
static std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

// the under the hood panel stays hidden unless this browser went to /workings
static bool workingsOn(const httplib::Request& req) {
    return req.get_header_value("Cookie").find("workings=on") != std::string::npos;
}

int main() {
    Store store;
    store.start();
    std::cout << "Replayed " << store.linesReplayed() << " events from data/events.log\n";

    httplib::Server server;

    // style.css, map.js, the fonts and the sample files all come straight from the static folder
    server.set_mount_point("/static", "static");

    server.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("<h1>CatMap is alive</h1>", "text/html");
        });

    // a screen filled with its sample data, so screens get built before the real data exists.
    // /preview/map = templates/map.html filled with static/sample/map.json.
    // new inja environment every time, cause inja remembers included files and
    // then edits to layout.html wouldn't show till a restart
    server.Get(R"(/preview/([a-z]+))", [](const httplib::Request& req, httplib::Response& res) {
        std::string name = req.matches[1];
        std::string sample = readFile("static/sample/" + name + ".json");
        if (sample.empty()) {
            res.status = 404;
            res.set_content("there's no static/sample/" + name + ".json yet", "text/plain; charset=utf-8");
            return;
        }
        try {
            inja::Environment env{ "templates/" };
            nlohmann::json data = nlohmann::json::parse(sample);
            res.set_content(env.render_file(name + ".html", data), "text/html; charset=utf-8");
        }
        catch (const std::exception& e) {
            // show what broke instead of a blank page
            res.status = 500;
            res.set_content("couldn't show " + name + ".html\n\n" + e.what(), "text/plain; charset=utf-8");
        }
        });

    // turns the under the hood panel on or off, only for the browser that opened it (the demo laptop)
    server.Get("/workings", [](const httplib::Request& req, httplib::Response& res) {
        bool on = !workingsOn(req);
        res.set_header("Set-Cookie", std::string("workings=") + (on ? "on" : "off") + "; Path=/; Max-Age=31536000");
        res.set_redirect("/");
        });

#ifdef _WIN32
    // windows quietly lets a second program share a port, so two CatMap windows would both
    // "run" and pages would come from either one. this keeps port 8080 ours alone
    server.set_socket_options([](socket_t sock) {
        int yes = 1;
        setsockopt(sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&yes), sizeof(yes));
        });
#endif

    // grab the port first, so a second CatMap window says what's wrong instead of just closing
    if (!server.bind_to_port("0.0.0.0", 8080)) {
        std::cout << "CatMap couldn't start: something else is already using port 8080.\n"
                  << "Close the other CatMap window and run it again.\n";
        return 1;
    }
    std::cout << "CatMap is running at http://localhost:8080\n";
    server.listen_after_bind();
}
