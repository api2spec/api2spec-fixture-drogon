#include <drogon/drogon.h>

using namespace drogon;

int main() {
    // Health routes
    app().registerHandler("/health",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            Json::Value json;
            json["status"] = "ok";
            json["version"] = "0.1.0";
            auto resp = HttpResponse::newHttpJsonResponse(json);
            callback(resp);
        }, {Get});

    app().registerHandler("/health/ready",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            Json::Value json;
            json["status"] = "ready";
            json["version"] = "0.1.0";
            auto resp = HttpResponse::newHttpJsonResponse(json);
            callback(resp);
        }, {Get});

    // User routes
    app().registerHandler("/users",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            Json::Value users(Json::arrayValue);
            Json::Value u1, u2;
            u1["id"] = 1; u1["name"] = "Alice"; u1["email"] = "alice@example.com";
            u2["id"] = 2; u2["name"] = "Bob"; u2["email"] = "bob@example.com";
            users.append(u1); users.append(u2);
            callback(HttpResponse::newHttpJsonResponse(users));
        }, {Get});

    app().registerHandler("/users/{id}",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, int id) {
            Json::Value json;
            json["id"] = id;
            json["name"] = "Sample User";
            json["email"] = "user@example.com";
            callback(HttpResponse::newHttpJsonResponse(json));
        }, {Get});

    app().registerHandler("/users",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            auto body = req->getJsonObject();
            if (!body) {
                Json::Value error;
                error["error"] = "Invalid or missing JSON body";
                auto resp = HttpResponse::newHttpJsonResponse(error);
                resp->setStatusCode(k400BadRequest);
                callback(resp);
                return;
            }
            Json::Value json;
            json["id"] = 1;
            json["name"] = (*body)["name"];
            json["email"] = (*body)["email"];
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k201Created);
            callback(resp);
        }, {Post});

    app().registerHandler("/users/{id}",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, int id) {
            auto body = req->getJsonObject();
            if (!body) {
                Json::Value error;
                error["error"] = "Invalid or missing JSON body";
                auto resp = HttpResponse::newHttpJsonResponse(error);
                resp->setStatusCode(k400BadRequest);
                callback(resp);
                return;
            }
            Json::Value json;
            json["id"] = id;
            json["name"] = (*body)["name"];
            json["email"] = (*body)["email"];
            callback(HttpResponse::newHttpJsonResponse(json));
        }, {Put});

    app().registerHandler("/users/{id}",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, int id) {
            auto resp = HttpResponse::newHttpResponse();
            resp->setStatusCode(k204NoContent);
            callback(resp);
        }, {Delete});

    app().registerHandler("/users/{userId}/posts",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, int userId) {
            Json::Value posts(Json::arrayValue);
            Json::Value p;
            p["id"] = 1; p["userId"] = userId; p["title"] = "User Post"; p["body"] = "Content";
            posts.append(p);
            callback(HttpResponse::newHttpJsonResponse(posts));
        }, {Get});

    // Post routes
    app().registerHandler("/posts",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            Json::Value posts(Json::arrayValue);
            Json::Value p1, p2;
            p1["id"] = 1; p1["userId"] = 1; p1["title"] = "First Post"; p1["body"] = "Hello world";
            p2["id"] = 2; p2["userId"] = 1; p2["title"] = "Second Post"; p2["body"] = "Another post";
            posts.append(p1); posts.append(p2);
            callback(HttpResponse::newHttpJsonResponse(posts));
        }, {Get});

    app().registerHandler("/posts/{id}",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, int id) {
            Json::Value json;
            json["id"] = id; json["userId"] = 1; json["title"] = "Sample Post"; json["body"] = "Post body";
            callback(HttpResponse::newHttpJsonResponse(json));
        }, {Get});

    app().registerHandler("/posts",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
            auto body = req->getJsonObject();
            if (!body) {
                Json::Value error;
                error["error"] = "Invalid or missing JSON body";
                auto resp = HttpResponse::newHttpJsonResponse(error);
                resp->setStatusCode(k400BadRequest);
                callback(resp);
                return;
            }
            Json::Value json;
            json["id"] = 1;
            json["userId"] = (*body)["userId"];
            json["title"] = (*body)["title"];
            json["body"] = (*body)["body"];
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k201Created);
            callback(resp);
        }, {Post});

    app().addListener("0.0.0.0", 8080);
    app().run();
}
