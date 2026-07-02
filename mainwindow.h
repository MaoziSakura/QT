#pragma once

#include <QMainWindow>
#include <memory>

#include "vlc_engine.h"

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow* ui;  // NOLINT

private:
    std::unique_ptr<VlcEngine> vlc_engine_ptr_ = std::make_unique<VlcEngine>();
    void ConnectButtonSignals();
    void ConnectCutomSignals();
    void PlayMedia();
    void GetFilePath();
    void ProcessMediaStatusSignals(bool is_playerstat);
    void VideoWidgetInfoProcess();
};
