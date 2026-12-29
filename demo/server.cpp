#include "tree_snapshot.hpp"
#include "scenarios.hpp"
#include "../third_party/cpp-httplib/httplib.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
    std::string read_file(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Unable to read demo asset.");
        }
        std::ostringstream contents;
        contents << file.rdbuf();
        return contents.str();
    }

    bool parse_int(const std::string &text, int &value)
    {
        if (text.empty())
        {
            return false;
        }

        const char *begin = text.data();
        const char *end = begin + text.size();
        const auto result = std::from_chars(begin, end, value);
        return result.ec == std::errc{} && result.ptr == end;
    }

    void set_json(httplib::Response &response, const std::string &body, int status = 200)
    {
        response.status = status;
        response.set_content(body, "application/json; charset=utf-8");
    }

    void set_error(httplib::Response &response, const char *message, int status)
    {
        set_json(response, std::string("{\"error\":\"") + message + "\"}", status);
    }

    void append_trace_event(std::string &events, const gyx::red_black_tree<int> &tree,
                            const char *action, const gyx::rbt_base_node *focus)
    {
        std::string focus_json = "null";
        if (focus != nullptr && focus != tree.nil)
        {
            focus_json = std::to_string(static_cast<const gyx::RBTnode<int> *>(focus)->val);
        }
        if (!events.empty())
        {
            events += ',';
        }
        events += "{\"action\":\"" + std::string(action) +
                  "\",\"focus\":" + focus_json +
                  ",\"snapshot\":" + gyx_demo::tree_snapshot_json(tree) + "}";
    }

    std::string make_result(const std::string &result, const std::string &focus,
                            const gyx::red_black_tree<int> &tree)
    {
        return "{\"result\":" + result + ",\"focus\":" + focus +
               ",\"snapshot\":" + gyx_demo::tree_snapshot_json(tree) + "}";
    }

    std::string make_scenario_catalog()
    {
        std::string json = "{\"scenarios\":[";
        bool first = true;
        for (const auto &scenario : gyx_demo::scenarios)
        {
            if (!first)
            {
                json += ',';
            }
            first = false;
            json += "{\"id\":\"" + std::string(scenario.id) +
                    "\",\"category\":\"" + scenario.category +
                    "\",\"title\":\"" + scenario.title +
                    "\",\"description\":\"" + scenario.description +
                    "\",\"operation\":\"" +
                    (scenario.operation == gyx_demo::scenario_operation::insert ? "insert" : "erase") +
                    "\",\"value\":" + std::to_string(scenario.value) + "}";
        }
        json += "]}";
        return json;
    }

    const gyx_demo::scenario_definition *find_scenario(const std::string &id)
    {
        for (const auto &scenario : gyx_demo::scenarios)
        {
            if (id == scenario.id)
            {
                return &scenario;
            }
        }
        return nullptr;
    }
}

int main()
{
    const auto web_dir = std::filesystem::path(__FILE__).parent_path() / "web";
    const std::string index_html = read_file(web_dir / "index.html");
    const std::string app_js = read_file(web_dir / "app.js");
    const std::string style_css = read_file(web_dir / "style.css");

    gyx::red_black_tree<int> tree;
    std::mutex tree_mutex;
    std::string trace_events;
    httplib::Server server;

    tree.set_trace_callback([&trace_events](const gyx::red_black_tree<int> &observed,
                                           const char *action,
                                           const gyx::rbt_base_node *focus)
                             {
                                 append_trace_event(trace_events, observed, action, focus);
                             });

    server.Get("/", [&index_html](const httplib::Request &, httplib::Response &response)
               { response.set_content(index_html, "text/html; charset=utf-8"); });
    server.Get("/app.js", [&app_js](const httplib::Request &, httplib::Response &response)
               { response.set_content(app_js, "text/javascript; charset=utf-8"); });
    server.Get("/style.css", [&style_css](const httplib::Request &, httplib::Response &response)
               { response.set_content(style_css, "text/css; charset=utf-8"); });

    server.Get("/api/state", [&tree, &tree_mutex](const httplib::Request &, httplib::Response &response)
               {
                   std::lock_guard<std::mutex> lock(tree_mutex);
                   set_json(response, "{\"snapshot\":" + gyx_demo::tree_snapshot_json(tree) + ",\"focus\":null}");
               });

    server.Get("/api/scenarios", [](const httplib::Request &, httplib::Response &response)
               { set_json(response, make_scenario_catalog()); });

    server.Post("/api/scenario", [](const httplib::Request &request, httplib::Response &response)
                {
                    if (!request.has_param("id"))
                    {
                        set_error(response, "Missing scenario id.", 400);
                        return;
                    }

                    const auto *scenario = find_scenario(request.get_param_value("id"));
                    if (scenario == nullptr)
                    {
                        set_error(response, "Unknown scenario.", 404);
                        return;
                    }

                    gyx::red_black_tree<int> scenario_tree;
                    for (int value : scenario->setup)
                    {
                        scenario_tree.insert(value);
                    }
                    const std::string initial_snapshot = gyx_demo::tree_snapshot_json(scenario_tree);

                    std::string trace_events;
                    scenario_tree.set_trace_callback([&trace_events](const gyx::red_black_tree<int> &observed,
                                                                     const char *action,
                                                                     const gyx::rbt_base_node *focus)
                                                      {
                                                          append_trace_event(trace_events, observed, action, focus);
                                                      });

                    if (scenario->operation == gyx_demo::scenario_operation::insert)
                    {
                        scenario_tree.insert(scenario->value);
                    }
                    else
                    {
                        scenario_tree.erase(scenario->value);
                    }

                    const std::string focus =
                        scenario->operation == gyx_demo::scenario_operation::insert
                            ? std::to_string(scenario->value)
                            : "null";
                    const std::string body =
                        "{\"title\":\"" + std::string(scenario->title) +
                        "\",\"description\":\"" + scenario->description +
                        "\",\"operation\":\"" +
                        (scenario->operation == gyx_demo::scenario_operation::insert ? "insert" : "erase") +
                        "\",\"value\":" + std::to_string(scenario->value) +
                        ",\"initialSnapshot\":" + initial_snapshot +
                        ",\"trace\":[" + trace_events +
                        "],\"snapshot\":" + gyx_demo::tree_snapshot_json(scenario_tree) +
                        ",\"focus\":" + focus + "}";
                    set_json(response, body);
                });

    server.Post("/api/operation", [&tree, &tree_mutex, &trace_events](const httplib::Request &request, httplib::Response &response)
                {
                    if (!request.has_param("op"))
                    {
                        set_error(response, "Missing operation.", 400);
                        return;
                    }

                    const std::string operation = request.get_param_value("op");
                    if (operation != "insert" && operation != "erase" &&
                        operation != "find" && operation != "clear")
                    {
                        set_error(response, "Unknown operation.", 400);
                        return;
                    }

                    int value = 0;
                    if (operation != "clear" &&
                        (!request.has_param("value") ||
                         !parse_int(request.get_param_value("value"), value)))
                    {
                        set_error(response, "Enter a valid 32-bit integer.", 400);
                        return;
                    }

                    std::lock_guard<std::mutex> lock(tree_mutex);
                    trace_events.clear();
                    std::string result;
                    std::string focus = "null";

                    if (operation == "insert")
                    {
                        const bool inserted = tree.insert(value).second;
                        result = std::string("{\"inserted\":") + (inserted ? "true}" : "false}");
                        focus = std::to_string(value);
                    }
                    else if (operation == "erase")
                    {
                        const bool erased = tree.erase(value) != 0;
                        result = std::string("{\"erased\":") + (erased ? "true}" : "false}");
                    }
                    else if (operation == "find")
                    {
                        const bool found = tree.contains(value);
                        result = std::string("{\"found\":") + (found ? "true}" : "false}");
                        if (found)
                        {
                            focus = std::to_string(value);
                        }
                    }
                    else
                    {
                        const auto removed = tree.clear();
                        result = "{\"cleared\":" + std::to_string(removed) + "}";
                    }

                    result.pop_back();
                    result += ",\"trace\":[" + trace_events + "]}";
                    set_json(response, make_result(result, focus, tree));
                });

    std::cout << "Red-black tree demo: http://127.0.0.1:8765\n"
              << "Press Ctrl+C to stop.\n";
    if (!server.listen("127.0.0.1", 8765))
    {
        std::cerr << "Could not start the local server on port 8765.\n";
        return 1;
    }
}
