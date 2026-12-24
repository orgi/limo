#include "downloader.h"
#include "../core/nexus/api.h"
#include "../core/pathutils.h"
#include <QUrl>
#include <chrono>
#include <format>
#include <fstream>
#include <regex>

namespace sfs = std::filesystem;
namespace pu = path_utils;


Downloader::Downloader(QObject* parent) : QObject{ parent } {}

void Downloader::startDownload(const ImportModInfo& info)
{
  is_canceled_ = false;
  QMetaObject::invokeMethod(this, [this, info]() { downloadMod(info); }, Qt::QueuedConnection);
}

void Downloader::cancelDownload()
{
  is_canceled_ = true;
}

bool Downloader::isCanceled() const
{
  return is_canceled_;
}

void Downloader::downloadMod(ImportModInfo info)
{
  info.last_action_was_successful = false;
  std::string error_message;
  try
  {
    if(info.remote_source.empty())
      info.remote_source = nexus::Api::getNexusPageUrl(info.remote_request_url);
    const std::string download_url =
      info.remote_request_url.empty()
        ? nexus::Api::getDownloadUrl(info.remote_source, info.remote_file_id)
        : nexus::Api::getDownloadUrl(info.remote_request_url);
    info.remote_download_url = QUrl(download_url.c_str()).toEncoded().toStdString();
    if(!nexus::Api::initModInfo(info))
      throw std::runtime_error("Failed to get information about the file from NexusMods.");
    downloadFile(info);
    info.last_action_was_successful = true;
  }
  catch(std::exception& error)
  {
    error_message = error.what();
  }
  catch(...)
  {
    error_message = "An unexpected error occured!";
  }

  if(info.last_action_was_successful)
  {
    emit downloadComplete(info);
    return;
  }
  const std::string& name =
    info.remote_file_name.empty() ? info.remote_source : info.remote_file_name;
  emit downloadFailed(std::format("\"{}\": {}", name, error_message).c_str());
}

void Downloader::downloadFile(ImportModInfo& info)
{
  emit logMessage(Log::LOG_DEBUG,
                  std::format("Downloading from : '{}'", info.remote_download_url).c_str());
  std::regex url_regex(R"(.*/(.*)\?.*)");
  std::smatch match;
  if(!std::regex_match(info.remote_download_url, match, url_regex))
    throw std::runtime_error(std::format("Invalid download URL \"{}\"", info.remote_download_url));
  const sfs::path download_path = info.target_path;
  if(!sfs::exists(download_path))
    sfs::create_directories(download_path);

  std::string file_name_str = match[1].str();
  auto pos = file_name_str.find("%20");
  while(pos != std::string::npos)
  {
    file_name_str.replace(pos, 3, " ");
    pos = file_name_str.find("%20");
  }
  sfs::path file_name = file_name_str;
  const std::string file_name_prefix = file_name.stem();
  const std::string extension = file_name.extension();
  int suffix = 1;
  while(pu::exists(download_path / file_name))
  {
    file_name = file_name_prefix + "(" + std::to_string(suffix) + ")" + extension;
    suffix++;
  }

  const sfs::path file_path = download_path / file_name;
  std::ofstream fstream(file_path, std::ios::binary);
  if(!fstream.is_open())
    throw std::runtime_error("Failed to write to disk.");

  using Clock = std::chrono::steady_clock;
  bool message_sent = false;
  bool has_stalled = false;
  float last_progress = 0.0f;
  long last_size = 0;
  auto last_data_time = Clock::now();
  // This is called at least about once per second, even if no data is received.
  const auto progress_callback = [&](auto download_total,
                                     auto download_now,
                                     auto upload_total,
                                     auto upload_now,
                                     intptr_t user_data)
  {
    if(is_canceled_)
      return false;

    if(!message_sent && download_total > 0)
    {
      emit logMessage(Log::LOG_INFO,
                      std::format("Downloading \"{}\" with size: {}...",
                                  file_name.string(),
                                  sizeToString(download_total))
                        .c_str());
      message_sent = true;
    }

    if(download_now != last_size)
    {
      last_size = download_now;
      last_data_time = Clock::now();
    }
    else if(Clock::now() - last_data_time > std::chrono::seconds(STALL_TIMEOUT_SECONDS))
    {
      has_stalled = true;
      return false;
    }

    if(download_total > 0)
    {
      const float progress = (float)download_now / (float)download_total;
      if(progress - last_progress >= 0.005f)
      {
        last_progress = progress;
        emit updateProgress(progress);
      }
    }
    return true;
  };
  const cpr::Response response = cpr::Download(
    fstream, cpr::Url(info.remote_download_url), cpr::ProgressCallback(progress_callback));
  fstream.close();

  std::string error_message;
  if(is_canceled_)
    error_message = "Download canceled.";
  else if(has_stalled)
    error_message =
      std::format("Download aborted, no data received for {} seconds.", STALL_TIMEOUT_SECONDS);
  else if(response.error.code != cpr::ErrorCode::OK)
    error_message = std::format("Download failed: {}", response.error.message);
  else if(response.status_code != 200)
    error_message = std::format("Download failed with response: \"{}\" (code {}).",
                                response.status_line,
                                response.status_code);
  else if(!fstream)
    error_message = "Failed to write to disk.";
  if(!error_message.empty())
  {
    sfs::remove(file_path);
    throw std::runtime_error(error_message);
  }

  info.local_source = file_path;
  info.current_path = info.local_source;
}

std::string Downloader::sizeToString(long size)
{
  long last_size = 0;
  int exp = 0;
  const std::vector<std::string> units{ "B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB" };
  while(size > 1024 && exp < units.size())
  {
    last_size = size;
    size /= 1024;
    exp++;
  }
  last_size /= 1.024;
  std::string size_string = std::to_string(size);
  const int first_digit = (last_size / 100) % 10;
  const int second_digit = (last_size / 10) % 10;
  if(first_digit != 0 || second_digit != 0)
    size_string += "." + std::to_string(first_digit);
  if(second_digit != 0)
    size_string += std::to_string(second_digit);
  return size_string + units[exp];
}
