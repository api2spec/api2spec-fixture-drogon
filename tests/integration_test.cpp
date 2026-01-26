#include <drogon/drogon.h>
#include <drogon/drogon_test.h>
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

using namespace drogon;

// Forward declaration - we'll include the route setup
void setupRoutes();

class DrogonIntegrationTest : public ::testing::Test {
protected:
    static std::thread serverThread;
    static bool serverRunning;
    static std::shared_ptr<HttpClient> client;

    static void SetUpTestSuite() {
        if (!serverRunning) {
            serverThread = std::thread([]() {
                setupRoutes();
                app().addListener("127.0.0.1", 8080);
                app().run();
            });

            // Wait for server to start
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            serverRunning = true;
            client = HttpClient::newHttpClient("http://127.0.0.1:8080");
        }
    }

    static void TearDownTestSuite() {
        if (serverRunning) {
            app().quit();
            if (serverThread.joinable()) {
                serverThread.join();
            }
            serverRunning = false;
        }
    }

    std::pair<int, Json::Value> syncRequest(HttpMethod method, const std::string& path,
                                            const Json::Value* body = nullptr) {
        std::promise<std::pair<int, Json::Value>> promise;
        auto future = promise.get_future();

        auto req = HttpRequest::newHttpRequest();
        req->setPath(path);
        req->setMethod(method);

        if (body) {
            req = HttpRequest::newHttpJsonRequest(*body);
            req->setPath(path);
            req->setMethod(method);
        }

        client->sendRequest(req, [&promise](ReqResult result, const HttpResponsePtr& response) {
            if (result == ReqResult::Ok && response) {
                auto json = response->getJsonObject();
                if (json) {
                    promise.set_value({response->getStatusCode(), *json});
                } else {
                    promise.set_value({response->getStatusCode(), Json::Value()});
                }
            } else {
                promise.set_value({-1, Json::Value()});
            }
        });

        return future.get();
    }
};

std::thread DrogonIntegrationTest::serverThread;
bool DrogonIntegrationTest::serverRunning = false;
std::shared_ptr<HttpClient> DrogonIntegrationTest::client;

// ==================== Health Endpoint Tests ====================

TEST_F(DrogonIntegrationTest, Health_ReturnsOkStatus) {
    auto [code, json] = syncRequest(Get, "/health");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["status"].asString(), "ok");
    EXPECT_EQ(json["version"].asString(), "0.1.0");
}

TEST_F(DrogonIntegrationTest, HealthReady_ReturnsReadyStatus) {
    auto [code, json] = syncRequest(Get, "/health/ready");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["status"].asString(), "ready");
    EXPECT_EQ(json["version"].asString(), "0.1.0");
}

// ==================== Users Endpoint Tests ====================

TEST_F(DrogonIntegrationTest, GetUsers_ReturnsUserList) {
    auto [code, json] = syncRequest(Get, "/users");

    EXPECT_EQ(code, 200);
    EXPECT_TRUE(json.isArray());
    EXPECT_GE(json.size(), 2u);
    EXPECT_EQ(json[0]["name"].asString(), "Alice");
    EXPECT_EQ(json[1]["name"].asString(), "Bob");
}

TEST_F(DrogonIntegrationTest, GetUserById_ReturnsUser) {
    auto [code, json] = syncRequest(Get, "/users/1");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["id"].asInt(), 1);
    EXPECT_FALSE(json["name"].asString().empty());
    EXPECT_FALSE(json["email"].asString().empty());
}

TEST_F(DrogonIntegrationTest, GetUserById_WithDifferentId_ReturnsUserWithThatId) {
    auto [code, json] = syncRequest(Get, "/users/42");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["id"].asInt(), 42);
}

TEST_F(DrogonIntegrationTest, CreateUser_WithValidData_Returns201) {
    Json::Value body;
    body["name"] = "Charlie";
    body["email"] = "charlie@example.com";

    auto [code, json] = syncRequest(Post, "/users", &body);

    EXPECT_EQ(code, 201);
    EXPECT_EQ(json["name"].asString(), "Charlie");
    EXPECT_EQ(json["email"].asString(), "charlie@example.com");
    EXPECT_TRUE(json.isMember("id"));
}

TEST_F(DrogonIntegrationTest, UpdateUser_WithValidData_Returns200) {
    Json::Value body;
    body["name"] = "Alice Updated";
    body["email"] = "alice.updated@example.com";

    auto [code, json] = syncRequest(Put, "/users/1", &body);

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["id"].asInt(), 1);
    EXPECT_EQ(json["name"].asString(), "Alice Updated");
    EXPECT_EQ(json["email"].asString(), "alice.updated@example.com");
}

TEST_F(DrogonIntegrationTest, DeleteUser_Returns204) {
    std::promise<int> promise;
    auto future = promise.get_future();

    auto req = HttpRequest::newHttpRequest();
    req->setPath("/users/1");
    req->setMethod(Delete);

    client->sendRequest(req, [&promise](ReqResult result, const HttpResponsePtr& response) {
        if (result == ReqResult::Ok && response) {
            promise.set_value(response->getStatusCode());
        } else {
            promise.set_value(-1);
        }
    });

    int code = future.get();
    EXPECT_EQ(code, 204);
}

TEST_F(DrogonIntegrationTest, GetUserPosts_ReturnsPostsList) {
    auto [code, json] = syncRequest(Get, "/users/1/posts");

    EXPECT_EQ(code, 200);
    EXPECT_TRUE(json.isArray());
    EXPECT_GE(json.size(), 1u);
    EXPECT_EQ(json[0]["userId"].asInt(), 1);
    EXPECT_TRUE(json[0].isMember("title"));
    EXPECT_TRUE(json[0].isMember("body"));
}

TEST_F(DrogonIntegrationTest, GetUserPosts_WithDifferentUserId_ReturnsPostsForThatUser) {
    auto [code, json] = syncRequest(Get, "/users/5/posts");

    EXPECT_EQ(code, 200);
    EXPECT_TRUE(json.isArray());
    if (json.size() > 0) {
        EXPECT_EQ(json[0]["userId"].asInt(), 5);
    }
}

// ==================== Posts Endpoint Tests ====================

TEST_F(DrogonIntegrationTest, GetPosts_ReturnsPostsList) {
    auto [code, json] = syncRequest(Get, "/posts");

    EXPECT_EQ(code, 200);
    EXPECT_TRUE(json.isArray());
    EXPECT_GE(json.size(), 2u);
    EXPECT_EQ(json[0]["title"].asString(), "First Post");
    EXPECT_EQ(json[1]["title"].asString(), "Second Post");
}

TEST_F(DrogonIntegrationTest, GetPostById_ReturnsPost) {
    auto [code, json] = syncRequest(Get, "/posts/1");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["id"].asInt(), 1);
    EXPECT_TRUE(json.isMember("userId"));
    EXPECT_TRUE(json.isMember("title"));
    EXPECT_TRUE(json.isMember("body"));
}

TEST_F(DrogonIntegrationTest, GetPostById_WithDifferentId_ReturnsPostWithThatId) {
    auto [code, json] = syncRequest(Get, "/posts/99");

    EXPECT_EQ(code, 200);
    EXPECT_EQ(json["id"].asInt(), 99);
}

TEST_F(DrogonIntegrationTest, CreatePost_WithValidData_Returns201) {
    Json::Value body;
    body["userId"] = 1;
    body["title"] = "New Post";
    body["body"] = "This is the content of the new post";

    auto [code, json] = syncRequest(Post, "/posts", &body);

    EXPECT_EQ(code, 201);
    EXPECT_EQ(json["userId"].asInt(), 1);
    EXPECT_EQ(json["title"].asString(), "New Post");
    EXPECT_EQ(json["body"].asString(), "This is the content of the new post");
    EXPECT_TRUE(json.isMember("id"));
}

// ==================== Error Case Tests ====================

TEST_F(DrogonIntegrationTest, NonExistentEndpoint_Returns404) {
    std::promise<int> promise;
    auto future = promise.get_future();

    auto req = HttpRequest::newHttpRequest();
    req->setPath("/nonexistent");
    req->setMethod(Get);

    client->sendRequest(req, [&promise](ReqResult result, const HttpResponsePtr& response) {
        if (result == ReqResult::Ok && response) {
            promise.set_value(response->getStatusCode());
        } else {
            promise.set_value(-1);
        }
    });

    int code = future.get();
    EXPECT_EQ(code, 404);
}

TEST_F(DrogonIntegrationTest, WrongMethod_Returns405OrHandled) {
    std::promise<int> promise;
    auto future = promise.get_future();

    auto req = HttpRequest::newHttpRequest();
    req->setPath("/health");
    req->setMethod(Delete);

    client->sendRequest(req, [&promise](ReqResult result, const HttpResponsePtr& response) {
        if (result == ReqResult::Ok && response) {
            promise.set_value(response->getStatusCode());
        } else {
            promise.set_value(-1);
        }
    });

    int code = future.get();
    // Drogon may return 404 or 405 for wrong method
    EXPECT_TRUE(code == 404 || code == 405);
}

// Route setup function
void setupRoutes() {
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
            Json::Value json;
            json["id"] = 1;
            json["userId"] = (*body)["userId"];
            json["title"] = (*body)["title"];
            json["body"] = (*body)["body"];
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k201Created);
            callback(resp);
        }, {Post});
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
