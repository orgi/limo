#include "taskprogressbar.h"


TaskProgressBar::TaskProgressBar(QWidget* parent) : QProgressBar(parent)
{
  setValue(0);
  setTaskRunning(false);
}

void TaskProgressBar::setTaskRunning(bool running)
{
  received_progress_ = false;
  last_progress_ = 0.0f;
  last_progress_update_time_ = std::chrono::high_resolution_clock::now();
  setEnabled(running);
  setVisible(running);
  setMaximum(0);
  setMinimum(0);
}

void TaskProgressBar::updateProgress(float progress)
{
  if(!received_progress_)
  {
    const auto now = std::chrono::high_resolution_clock::now();
    const long duration_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_update_time_)
        .count();
    if(duration_ms > 100)
      last_progress_update_time_ = now;
    received_progress_ = true;
  }
  setMaximum(100);
  setMinimum(0);
  setValue(static_cast<int>(progress * 100));
  if(progress - last_progress_ >= 0.01f)
  {
    const auto now = std::chrono::high_resolution_clock::now();
    const long msecs_elapsed =
      std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_update_time_)
        .count();
    const int remaining_sec =
      (static_cast<double>(msecs_elapsed) * static_cast<double>((1.0 - progress) / progress)) /
      1000.0;
    const int hours = remaining_sec / 3600;
    const int minutes = (remaining_sec / 60) % 60;
    const int seconds = remaining_sec % 60;
    QString duration_str = "";
    if(hours > 0)
      duration_str.append(QString::number(hours) + "h ");
    if(minutes > 0 || hours > 0)
      duration_str.append(QString::number(minutes) + "m ");
    if(remaining_sec > 0)
    {
      duration_str.append(QString::number(seconds) + "s");
      setFormat("%p% - " + duration_str);
    }
    else
      resetFormat();
    last_progress_ = progress;
  }
}
