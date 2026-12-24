#include "choices.h"

using namespace fomod;


Choices::Choices(const Json::Value& json)
{
  module_name = json["module_name"].asString();
  remote_mod_id = json.get("remote_mod_id", -1).asInt64();
  for(const auto& json_step : json["steps"])
  {
    Step step{ json_step["name"].asString(), json_step["occurrence"].asInt(), {} };
    for(const auto& json_group : json_step["groups"])
    {
      Group group{ json_group["name"].asString(), {} };
      for(const auto& json_plugin : json_group["plugins"])
        group.plugins.emplace_back(json_plugin["name"].asString(),
                                   json_plugin["selected"].asBool());
      step.groups.push_back(group);
    }
    steps.push_back(step);
  }
}

Json::Value Choices::toJson() const
{
  Json::Value json;
  json["module_name"] = module_name;
  json["remote_mod_id"] = static_cast<Json::Int64>(remote_mod_id);
  json["steps"] = Json::arrayValue;
  for(const auto& step : steps)
  {
    Json::Value json_step;
    json_step["name"] = step.name;
    json_step["occurrence"] = step.occurrence;
    json_step["groups"] = Json::arrayValue;
    for(const auto& group : step.groups)
    {
      Json::Value json_group;
      json_group["name"] = group.name;
      json_group["plugins"] = Json::arrayValue;
      for(const auto& [name, selected] : group.plugins)
      {
        Json::Value json_plugin;
        json_plugin["name"] = name;
        json_plugin["selected"] = selected;
        json_group["plugins"].append(json_plugin);
      }
      json_step["groups"].append(json_group);
    }
    json["steps"].append(json_step);
  }
  return json;
}

bool Choices::belongsTo(const std::string& module_name, long remote_mod_id) const
{
  return this->module_name == module_name && (this->remote_mod_id == remote_mod_id ||
                                              this->remote_mod_id == -1 || remote_mod_id == -1);
}
