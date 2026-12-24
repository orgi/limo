/*!
 * \file taskprogressbar.h
 * \brief Header for the TaskProgressBar class.
 */

#pragma once

#include <QProgressBar>
#include <chrono>


/*!
 * \brief Displays the progress of a task and an estimate of the remaining time.
 */
class TaskProgressBar : public QProgressBar
{
  Q_OBJECT
public:
  /*!
   * \brief Constructor. The progress bar is hidden until a task is started.
   * \param parent Parent for this widget, this is passed to the constructor of QProgressBar.
   */
  explicit TaskProgressBar(QWidget* parent = nullptr);

  /*!
   * \brief Resets the progress, then shows or hides the progress bar.
   * \param running True if a new task has been started, false if there is none.
   */
  void setTaskRunning(bool running);
  /*!
   * \brief Updates the displayed progress and the estimate of the remaining time.
   * \param progress The new progress.
   */
  void updateProgress(float progress);

private:
  /*! \brief Timestamp representing the last time the progress bar has been updated. */
  std::chrono::time_point<std::chrono::high_resolution_clock> last_progress_update_time_;
  /*! \brief The last progress state. */
  float last_progress_ = 0.0f;
  /*! \brief Tracks whether any progress has been received since the last task was started. */
  bool received_progress_ = false;
};
