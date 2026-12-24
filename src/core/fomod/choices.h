/*!
 * \file choices.h
 * \brief Header for the Choices struct.
 */

#pragma once

#include <json/json.h>
#include <string>
#include <utility>
#include <vector>


/*!
 * \brief The fomod namespace contains classes used for parsing a FOMOD xml file and for
 * creating an installer.
 */
namespace fomod
{
/*!
 * \brief Stores the choices made during the installation of a fomod. Everything is identified by
 * name instead of by index, so that choices can be applied to a different version of the fomod.
 */
struct Choices
{
  /*! \brief Choices made for one PluginGroup. */
  struct Group
  {
    /*! \brief Group name. */
    std::string name;
    /*!
     * \brief Names of all plugins in the group and whether they were selected. This includes
     * plugins which were not selected, to distinguish them from plugins added by an update.
     */
    std::vector<std::pair<std::string, bool>> plugins;
  };

  /*! \brief Choices made during one InstallStep. */
  struct Step
  {
    /*! \brief Step name. */
    std::string name;
    /*! \brief Number of steps with the same name which precede this step in the fomod. */
    int occurrence = 0;
    /*! \brief Contains choices for every group in this step. */
    std::vector<Group> groups;
  };

  /*! \brief Module name of the fomod. */
  std::string module_name;
  /*! \brief If the fomod was retreived from a remote source: The mod id on the remote. */
  long remote_mod_id = -1;
  /*! \brief Contains only steps which were shown during the installation. */
  std::vector<Step> steps;

  /*! \brief Default constructor. */
  Choices() = default;
  /*!
   * \brief Initializes all members from a JSON object.
   * \param json The source for member values.
   */
  Choices(const Json::Value& json);

  /*!
   * \brief Serializes this struct to a JSON object.
   * \return The JSON object.
   */
  Json::Value toJson() const;
  /*!
   * \brief Checks if these choices were made for the given fomod.
   * \param module_name Module name of the fomod.
   * \param remote_mod_id Remote mod id of the fomod or -1 if it is not known.
   * \return True if the names are equal and the ids do not contradict each other.
   */
  bool belongsTo(const std::string& module_name, long remote_mod_id) const;
};
}
