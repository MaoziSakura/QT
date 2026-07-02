#include "mainwindow.h"

#include <QDebug>
#include <QFileDialog>
#include <QTime>

#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->ConnectButtonSignals();
    this->ConnectCutomSignals();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::ConnectButtonSignals()
{
    connect(ui->action_play, &QAction::triggered, this, &MainWindow::PlayMedia);
    connect(ui->action_openfile, &QAction::triggered, this, &MainWindow::GetFilePath);
    return;
}

void MainWindow::ConnectCutomSignals()
{
    connect(vlc_engine_ptr_->VlcSignal(),
            &VlcSignalProxy::TakeMediaParsedStatus,
            this,
            &MainWindow::ProcessMediaStatusSignals);
}

void MainWindow::PlayMedia()
{
    return;
}

void MainWindow::GetFilePath()
{
    bool vlc_playstat = false;

    // 使用QT开启选择文件页面
    QString file_path =
        QFileDialog::getOpenFileName(this, tr("choose file"), "", this->vlc_engine_ptr_->GetMediaFilter());
    qDebug() << file_path;
    vlc_engine_ptr_->CreateMedia(file_path.toUtf8().constData());
    // 判断是否为vlc可播放对象, 完成判断后会给QT发送自定义信号
    vlc_engine_ptr_->IsMediaPlayerable();
    return;
}

void MainWindow::ProcessMediaStatusSignals(bool is_playerstat)
{
    if (is_playerstat)
    {
        qDebug() << "媒体解析成功";
        VideoWidgetInfoProcess();
        vlc_engine_ptr_->PlayerSetMedia();
        vlc_engine_ptr_->SetVideoWidget(ui->video_widget->winId());
        vlc_engine_ptr_->PlayMedia();
    }
    else
    {
        qDebug() << "媒体解析失败";
    }
}

void MainWindow::VideoWidgetInfoProcess()
{
    QString video_new_time_text = QTime::fromMSecsSinceStartOfDay(0).toString("hh:mm:ss");
    QString video_total_time_text = vlc_engine_ptr_->GetMediaTimeLength();
    ui->play_button->setText("pause");
    ui->video_new_time->setText(video_new_time_text);
    ui->video_total_time->setText(video_total_time_text);
}
