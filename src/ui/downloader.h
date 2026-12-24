/*!
 * \file downloader.h
 * \brief Header for the Downloader class.
 */

#pragma once

#include "../core/importmodinfo.h"
#include "../core/log.h"
#include <QObject>
#include <atomic>


/*!
 * \brief Downloads mods from NexusMods. Lives in its own thread, so that downloads neither block
 * the UI nor the \ref ApplicationManager.
 */
class Downloader : public QObject
{
  Q_OBJECT
public:
  /*!
   * \brief Constructor.
   * \param parent Parent for this object, this is passed to the constructor of QObject.
   */
  explicit Downloader(QObject* parent = nullptr);

  /*!
   * \brief Begins downloading the given mod in the thread this object lives in, then returns
   * immediately. Only one download may be active at a time: After calling this, wait for
   * \ref downloadComplete or \ref downloadFailed before calling it again.
   * \param info Contains either a nxm URL or the NexusMods page of the mod and a file id.
   * The mod is downloaded to ImportModInfo::target_path.
   */
  void startDownload(const ImportModInfo& info);
  /*!
   * \brief Cancels the active download, if there is one. Can be called from any thread.
   * A canceled download emits \ref downloadFailed, unless it had already been completed.
   */
  void cancelDownload();
  /*!
   * \brief Checks if the most recently started download has been canceled. Can be called from any
   * thread.
   * \return True if canceled.
   */
  bool isCanceled() const;

private:
  /*! \brief Downloads are aborted after not receiving any data for this many seconds. */
  static constexpr int STALL_TIMEOUT_SECONDS = 300;

  /*! \brief Set to true to cancel the active download. */
  std::atomic<bool> is_canceled_ = false;

  /*!
   * \brief Downloads the given mod, then emits \ref downloadComplete or \ref downloadFailed.
   * \param info Contains data as described in \ref startDownload.
   */
  void downloadMod(ImportModInfo info);
  /*!
   * \brief Downloads the file at ImportModInfo::remote_download_url to ImportModInfo::target_path.
   * Never overwrites existing files.
   * \param info Contains the download URL and target path. The path to the new file is stored in
   * ImportModInfo::local_source and ImportModInfo::current_path.
   * \throws std::runtime_error When the file could not be downloaded completely. An incomplete
   * file is deleted.
   */
  void downloadFile(ImportModInfo& info);
  /*!
   * \brief Converts the given number of bytes to a string.
   * \param size Number of bytes.
   * \return The size with a binary prefix, e.g. "1.5MiB".
   */
  static std::string sizeToString(long size);

signals:
  /*!
   * \brief Signals successful completion of a download.
   * \param info ImportModInfo::local_source contains the path to the downloaded file.
   */
  void downloadComplete(ImportModInfo info);
  /*!
   * \brief Signals a failed or canceled download.
   * \param message Contains the name or NexusMods page of the mod and describes the error.
   */
  void downloadFailed(QString message);
  /*!
   * \brief Informs about the progress of the active download.
   * \param progress The progress.
   */
  void updateProgress(float progress);
  /*!
   * \brief Sends a log message to the logging window.
   * \param log_level Type of message.
   * \param message Message to be displayed.
   */
  void logMessage(Log::LogLevel log_level, QString message);
};
