#include "httplib.h"
#include "inja.hpp"
#include "nlohmann/json.hpp"
#include "Store.h"
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

using json = nlohmann::json;

// the whole file as a string, or "" if it isn't there
static std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

static long long now() { return (long long)std::time(nullptr); }

// one cookie's value, like "abc123" out of "workings=on; catmap=abc123". "" if it's not there
static std::string cookieValue(const httplib::Request& req, const std::string& name) {
    std::string all = "; " + req.get_header_value("Cookie");
    size_t at = all.find("; " + name + "=");
    if (at == std::string::npos) return "";
    size_t start = at + name.size() + 3;
    size_t end = all.find(';', start);
    return all.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

// the under the hood panel stays hidden unless this browser went to /workings
static bool workingsOn(const httplib::Request& req) { return cookieValue(req, "workings") == "on"; }

// who's asking, from the catmap cookie. nullptr if they haven't picked a nickname yet.
// don't keep the pointer after recording a new USER line, the list it points into can move
static const User* currentUser(const Store& store, const httplib::Request& req) {
    return store.accounts.userByToken(cookieValue(req, "catmap"));
}

// true when the request comes from the laptop CatMap runs on, not from a phone
static bool fromThisLaptop(const httplib::Request& req) {
    return req.remote_addr == "127.0.0.1" || req.remote_addr == "::1" || req.remote_addr == "::ffff:127.0.0.1";
}

// the keys every screen gets (see the samples): user, message and workings
static json pageData(const User* u) {
    json data;
    data["user"] = { {"loggedIn", u != nullptr}, {"nickname", u != nullptr ? u->nickname : ""} };
    data["message"] = "";
    data["workings"] = json::array();
    return data;
}

// fills templates/<name>.html with data. a new inja environment every time, cause inja remembers
// included files and then edits to layout.html wouldn't show till a restart.
// if the template breaks, the page shows inja's error instead of going blank
static void render(httplib::Response& res, const std::string& name, const json& data) {
    try {
        inja::Environment env{ "templates/" };
        res.set_content(env.render_file(name + ".html", data), "text/html; charset=utf-8");
    }
    catch (const std::exception& e) {
        res.status = 500;
        res.set_content("couldn't show " + name + ".html\n\n" + e.what(), "text/plain; charset=utf-8");
    }
}

int main() {
    Store store;
    store.start();
    std::cout << "Replayed " << store.linesReplayed() << " events from data/events.log\n";

    httplib::Server server;

    // style.css, map.js, the fonts and the sample files all come straight from the static folder
    server.set_mount_point("/static", "static");

    // the map goes here later. for now it just says hi, and sends anyone without a nickname to pick one
    server.Get("/", [&store](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> hold(store.lock);
        const User* u = currentUser(store, req);
        if (u == nullptr) { res.set_redirect("/hello"); return; }
        res.set_content("<h1>CatMap is alive</h1><p>Hi " + u->nickname + (u->admin ? " (admin)" : "") + "</p>",
            "text/html; charset=utf-8");
        });

    // "what should we call you?"
    server.Get("/hello", [&store](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> hold(store.lock);
        if (currentUser(store, req) != nullptr) { res.set_redirect("/"); return; }
        json data = pageData(nullptr);
        data["error"] = "";
        render(res, "hello", data);
        });

    // picking a nickname: check it, write a USER line, and leave a cookie so the browser stays signed in
    server.Post("/hello", [&store](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> hold(store.lock);
        if (currentUser(store, req) != nullptr) { res.set_redirect("/"); return; }
        std::string nickname = Accounts::cleanNickname(req.get_param_value("nickname"));
        std::string error;
        if (!Accounts::isValidNickname(nickname))
            error = "Pick a nickname of 1 to 20 letters, numbers or spaces";
        else if (store.accounts.nicknameTaken(nickname))
            error = "Someone's already called that. Try another one";
        if (!error.empty()) {
            json data = pageData(nullptr);
            data["error"] = error;
            render(res, "hello", data);
            return;
        }
        std::string token = Accounts::newToken();
        int id = store.accounts.nextUserId();
        store.record("USER|" + std::to_string(id) + "|" + nickname + "|" + token + "|" + std::to_string(now()));
        res.set_header("Set-Cookie", "catmap=" + token + "; Path=/; Max-Age=31536000; HttpOnly; SameSite=Lax");
        res.set_redirect("/");
        });

    // switches admin on or off for whoever's signed in, but only on the laptop running CatMap.
    // phones get told no, so nobody can make themselves an admin from their phone
    server.Get("/admin", [&store](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> hold(store.lock);
        const User* u = currentUser(store, req);
        if (u == nullptr) { res.set_redirect("/hello"); return; }
        if (!fromThisLaptop(req)) {
            res.status = 403;
            res.set_content("Admin can only be switched on at the laptop running CatMap. Open localhost:8080/admin there.",
                "text/plain; charset=utf-8");
            return;
        }
        std::string onOff = u->admin ? "off" : "on";
        store.record("ADMIN|" + std::to_string(u->id) + "|" + onOff + "|" + std::to_string(now()));
        res.set_redirect("/");
        });

    // a screen filled with its sample data, so screens get built before the real data exists.
    // /preview/map = templates/map.html filled with static/sample/map.json
    server.Get(R"(/preview/([a-z]+))", [](const httplib::Request& req, httplib::Response& res) {
        std::string name = req.matches[1];
        std::string sample = readFile("static/sample/" + name + ".json");
        if (sample.empty()) {
            res.status = 404;
            res.set_content("there's no static/sample/" + name + ".json yet", "text/plain; charset=utf-8");
            return;
        }
        json data;
        try { data = json::parse(sample); }
        catch (const std::exception& e) {
            res.status = 500;
            res.set_content("static/sample/" + name + ".json isn't valid JSON\n\n" + e.what(), "text/plain; charset=utf-8");
            return;
        }
        render(res, name, data);
        });

    // turns the under the hood panel on or off, only for the browser that opened it (the demo laptop)
    server.Get("/workings", [](const httplib::Request& req, httplib::Response& res) {
        bool on = !workingsOn(req);
        res.set_header("Set-Cookie", std::string("workings=") + (on ? "on" : "off") + "; Path=/; Max-Age=31536000");
        res.set_redirect("/");
        });

#ifdef _WIN32
    // httplib turns on SO_REUSEADDR by default, and on windows that lets a second program
    // grab a port that's already in use, so two CatMap windows would both "run".
    // with no options a second CatMap can't bind, and closing and restarting still works
    server.set_socket_options([](socket_t) {});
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
