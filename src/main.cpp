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

using json=nlohmann::json;

// all of CatMap's data, built from the event log when the server starts
Store store;

// the server answers several phones at the same time, each on its own thread.
// every page that reads or changes the data locks this first, so only one at a time touches it
std::mutex dataLock;

// ---------- little helpers ----------

// the whole file as a string, or "" if it isn't there
std::string readFile(std::string path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) {
        return "";
    }
    std::stringstream text;
    text<<in.rdbuf();
    return text.str();
}

// seconds since 1970, the way every time in the log is written
long long now() {
    return (long long)time(nullptr);
}

// one cookie's value, like "abc123" out of "workings=on; catmap=abc123". "" if it's not there
std::string cookieValue(const httplib::Request& req,std::string name) {
    std::string all="; "+req.get_header_value("Cookie");
    std::string lookFor="; "+name+"=";
    size_t at=all.find(lookFor);
    if (at==std::string::npos) {
        return "";
    }
    size_t start=at+lookFor.size();
    size_t end=all.find(';',start);
    if (end==std::string::npos) {
        return all.substr(start);            // it was the last cookie
    }
    return all.substr(start,end-start);
}

// the under the hood panel stays hidden unless this browser went to /workings
bool workingsOn(const httplib::Request& req) {
    return cookieValue(req,"workings")=="on";
}

// who's asking, from the catmap cookie. nullptr if they haven't picked a nickname yet.
// don't keep the pointer after recording a new USER line, the list it points into can move
User* currentUser(const httplib::Request& req) {
    return store.accounts.userByToken(cookieValue(req,"catmap"));
}

// true when the request comes from the laptop CatMap runs on, not from a phone
bool fromThisLaptop(const httplib::Request& req) {
    std::string address=req.remote_addr;
    return address=="127.0.0.1"||address=="::1"||address=="::ffff:127.0.0.1";
}

// the keys every screen gets: user, message and workings
json pageData(User* u) {
    json data;
    data["user"]["loggedIn"]=false;
    data["user"]["nickname"]="";
    if (u!=nullptr) {
        data["user"]["loggedIn"]=true;
        data["user"]["nickname"]=u->nickname;
    }
    data["message"]="";
    data["workings"]=json::array();
    return data;
}

// fills templates/<name>.html with data and sends it.
// it makes a new inja environment every time, cause inja remembers files it already read
// and then changes to layout.html wouldn't show till a restart.
// if the template is broken, the page shows inja's error instead of going blank
void render(httplib::Response& res,std::string name,json data) {
    try {
        inja::Environment env("templates/");
        std::string page=env.render_file(name+".html",data);
        res.set_content(page,"text/html; charset=utf-8");
    }
    catch (std::exception& e) {
        res.status=500;
        res.set_content("couldn't show "+name+".html\n\n"+e.what(),"text/plain; charset=utf-8");
    }
}

// ---------- pages ----------

// the map goes here later. for now it says hi, and sends anyone without a nickname to pick one
void homePage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    std::string text="<h1>CatMap is alive</h1><p>Hi "+u->nickname;
    if (u->admin) {
        text=text+" (admin)";
    }
    text=text+"</p>";
    res.set_content(text,"text/html; charset=utf-8");
}

// "what should we call you?"
void helloPage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    if (currentUser(req)!=nullptr) {
        res.set_redirect("/");   // already has a nickname
        return;
    }
    json data=pageData(nullptr);
    data["error"]="";
    render(res,"hello",data);
}

// picking a nickname: check it, write a USER line, and leave a cookie so the browser stays signed in
void helloForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    if (currentUser(req)!=nullptr) {
        res.set_redirect("/");
        return;
    }
    std::string nickname=store.accounts.cleanNickname(req.get_param_value("nickname"));
    std::string error="";
    if (!store.accounts.isValidNickname(nickname)) {
        error="Pick a nickname of 1 to 20 letters, numbers or spaces";
    }
    else if (store.accounts.nicknameTaken(nickname)) {
        error="Someone's already called that. Try another one";
    }
    if (error!="") {
        json data=pageData(nullptr);
        data["error"]=error;
        render(res,"hello",data);
        return;
    }

    std::string token=store.accounts.newToken();
    int id=store.accounts.nextUserId();
    store.record("USER|"+std::to_string(id)+"|"+nickname+"|"+token+"|"+std::to_string(now()));
    // the cookie lasts a year. HttpOnly = the page's javascript can't read it
    res.set_header("Set-Cookie","catmap="+token+"; Path=/; Max-Age=31536000; HttpOnly; SameSite=Lax");
    res.set_redirect("/");
}

// switches admin on or off for whoever's signed in, but only on the laptop running CatMap.
// phones get told no, so nobody can make themselves an admin from their phone
void adminSwitch(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    if (!fromThisLaptop(req)) {
        res.status=403;
        res.set_content("Admin can only be switched on at the laptop running CatMap. Open localhost:8080/admin there.",
            "text/plain; charset=utf-8");
        return;
    }
    std::string onOff="on";
    if (u->admin) {
        onOff="off";
    }
    store.record("ADMIN|"+std::to_string(u->id)+"|"+onOff+"|"+std::to_string(now()));
    res.set_redirect("/");
}

// a screen filled with its sample data, so screens can be made before the real data exists.
// /preview/map = templates/map.html filled with static/sample/map.json
void previewPage(const httplib::Request& req,httplib::Response& res) {
    std::string name=req.matches[1];
    std::string sample=readFile("static/sample/"+name+".json");
    if (sample=="") {
        res.status=404;
        res.set_content("there's no static/sample/"+name+".json yet","text/plain; charset=utf-8");
        return;
    }
    json data;
    try {
        data=json::parse(sample);
    }
    catch (std::exception& e) {
        res.status=500;
        res.set_content("static/sample/"+name+".json isn't valid JSON\n\n"+e.what(),"text/plain; charset=utf-8");
        return;
    }
    render(res,name,data);
}

// turns the under the hood panel on or off, only for the browser that opened it (the demo laptop)
void workingsSwitch(const httplib::Request& req,httplib::Response& res) {
    std::string cookie="workings=on; Path=/; Max-Age=31536000";
    if (workingsOn(req)) {
        cookie="workings=off; Path=/; Max-Age=31536000";
    }
    res.set_header("Set-Cookie",cookie);
    res.set_redirect("/");
}

#ifdef _WIN32
// httplib normally turns on SO_REUSEADDR, and on windows that lets a second program
// take a port that's already in use, so two CatMap windows would both "run".
// setting no options means a second CatMap can't start, and closing and restarting still works
void noSocketOptions(socket_t sock) {
}
#endif

int main() {
    store.start();
    std::cout<<"Replayed "<<store.linesReplayed()<<" events from data/events.log\n";

    httplib::Server server;

    // style.css, map.js, the fonts and the sample files come straight from the static folder
    server.set_mount_point("/static","static");

    server.Get("/",homePage);
    server.Get("/hello",helloPage);
    server.Post("/hello",helloForm);
    server.Get("/admin",adminSwitch);
    server.Get("/preview/([a-z]+)",previewPage);
    server.Get("/workings",workingsSwitch);

#ifdef _WIN32
    server.set_socket_options(noSocketOptions);
#endif

    // grab the port first, so a second CatMap window says what's wrong instead of just closing
    if (!server.bind_to_port("0.0.0.0",8080)) {
        std::cout<<"CatMap couldn't start: something else is already using port 8080.\n";
        std::cout<<"Close the other CatMap window and run it again.\n";
        return 1;
    }
    std::cout<<"CatMap is running at http://localhost:8080\n";
    server.listen_after_bind();
    return 0;
}
