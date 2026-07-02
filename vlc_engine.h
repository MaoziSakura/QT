/***
 * @Author: MaoziSakura
 * @Date: 2026-06-12
 * @FilePath: /Test/vlc_engine.h
 * @LastEditTime: 2026-07-03
 * @Description:
 ***/
#pragma once

#include <QDebug>
#include <QString>
#include <QThread>
#include <QWidget>
#include <iostream>
#include <memory>

#include "vlc/vlc.h"

class VlcSignalProxy : public QObject
{
    Q_OBJECT
public:
    explicit VlcSignalProxy(QObject* parent = nullptr) : QObject(parent) {}
signals:
    void TakeMediaParsedStatus(bool status);
};

class VlcEngine
{
public:
    VlcEngine()
    {
        vlc_instance_.reset(libvlc_new(0, nullptr));
        vlc_player_.reset(libvlc_media_player_new(this->vlc_instance_.get()));
    }
    ~VlcEngine()
    {
        this->StopMedia();
    }
    // 禁止拷贝构造函数
    VlcEngine(const VlcEngine&) = delete;
    // 禁止拷贝赋值运算符
    VlcEngine& operator=(const VlcEngine&) = delete;
    // 默认的移动构造函数
    VlcEngine(VlcEngine&&) noexcept = default;
    // 默认的移动赋值运算符
    VlcEngine& operator=(VlcEngine&&) noexcept = default;

private:
    // 创建vlc引擎实例
    std::unique_ptr<libvlc_instance_t, decltype(&libvlc_release)> vlc_instance_{nullptr, libvlc_release};
    // 媒体文件对象
    std::unique_ptr<libvlc_media_t, decltype(&libvlc_media_release)> media_{nullptr, libvlc_media_release};
    // 播放器对象, 用于控制播放、暂停、停止、音量以及绑定渲染窗口
    std::unique_ptr<libvlc_media_player_t, decltype(&libvlc_media_player_release)> vlc_player_{
        nullptr, libvlc_media_player_release};
    // 创建一个QT自定义信号
    std::unique_ptr<VlcSignalProxy> signal_ = std::make_unique<VlcSignalProxy>();
    QString media_filter_ =
        "所有媒体文件 (*.mp4 *.mkv *.avi *.mp3 *.wav *.flac);;"
        "视频文件 (*.mp4 *.mkv *.avi *.mov *.flv *.wmv);;"
        "音频文件 (*.mp3 *.wav *.flac *.wma *.aac);;"
        "所有文件 (*.*)";

public:
    QString GetMediaFilter()
    {
        return media_filter_;
    }
    void CreateMedia(const char* path)
    {
        if (this->vlc_instance_ == nullptr)
        {
            std::cerr << "vlc核心未成功创建\n";
            return;
        }
        MediaRelease();
        media_.reset(libvlc_media_new_path(this->vlc_instance_.get(), path));
        return;
    }
    void PlayerSetMedia()
    {
        if (this->media_ == nullptr) std::cerr << "vlc媒体未创建\n";
        libvlc_media_player_set_media(this->vlc_player_.get(), this->media_.get());
    }

    void MediaRelease()
    {
        if (media_)
        {
            libvlc_event_manager_t* event_managet = libvlc_media_event_manager(media_.get());
            libvlc_event_detach(event_managet, libvlc_MediaParsedChanged, &VlcEngine::MediaStatusCallback, this);
        }
        this->media_.reset();
    }

    void TogglePlayPause()
    {
        if (libvlc_media_player_is_playing(this->vlc_player_.get()) == 1)
            this->PauseMedia();
        else
            this->PlayMedia();
    }

    // 继续播放
    void PlayMedia()
    {
        libvlc_media_player_play(this->vlc_player_.get());
    }

    // 暂停播放
    void PauseMedia()
    {
        libvlc_media_player_pause(this->vlc_player_.get());
    }

    // 终止播放
    void StopMedia()
    {
        libvlc_media_player_stop(this->vlc_player_.get());
        libvlc_media_player_set_media(this->vlc_player_.get(), nullptr);
        MediaRelease();
    }

    // 设置播放速度
    void SetPlaybackRate(float rate)
    {
        libvlc_media_player_set_rate(this->vlc_player_.get(), rate);
    }

    // 设置音量大小
    void SetVolume(int volume)
    {
        libvlc_audio_set_volume(this->vlc_player_.get(), volume);
    }

    void IsMediaPlayerable()
    {
        // 事件管理器, 用于监听媒体解析状态发生改变
        libvlc_event_manager_t* event_managet = libvlc_media_event_manager(media_.get());
        // 监控媒体文件解析状态, 当状态改变时会调用MediaStatusCallback回调函数
        libvlc_event_attach(event_managet, libvlc_MediaParsedChanged, &VlcEngine::MediaStatusCallback, this);
        // 异步的去解析一个媒体文件的元数据
        libvlc_media_parse_with_options(media_.get(), libvlc_media_parse_local, -1);
        return;
    }

    void SetVideoWidget(WId wid)
    {
        // 在linux中，将媒体播放器绑定到QWidget上
        libvlc_media_player_set_xwindow(vlc_player_.get(), wid);
        return;
    }

    QString GetMediaTimeLength()
    {
        libvlc_time_t video_duration_ms = libvlc_media_get_duration(media_.get());
        libvlc_time_t video_duration_s = video_duration_ms / 1000;
        libvlc_time_t hour = video_duration_s / 3600;
        libvlc_time_t minutes = (video_duration_s % 3600) / 60;
        libvlc_time_t seconds = video_duration_s % 60;
        QString video_time = QString("%1:%2:%3")
                                 .arg(hour, 2, 10, QChar('0'))
                                 .arg(minutes, 2, 10, QChar('0'))
                                 .arg(seconds, 2, 10, QChar('0'));
        return video_time;
    }

    VlcSignalProxy* VlcSignal() const
    {
        return this->signal_.get();
    }

    libvlc_instance_t* VlcInstance() const
    {
        return this->vlc_instance_.get();
    }

    libvlc_media_t* Media() const
    {
        return this->media_.get();
    }

    libvlc_media_player_t* VlcPlayer() const
    {
        return this->vlc_player_.get();
    }

private:
    static void MediaStatusCallback(const libvlc_event_t* p_event, void* p_user_data)
    {
        qDebug() << "success into media status callback";
        auto* vlc_engine = static_cast<VlcEngine*>(p_user_data);
        bool is_playable = false;
        // 同步获取当前媒体文件的解析状态
        libvlc_media_parsed_status_t status = libvlc_media_get_parsed_status(vlc_engine->media_.get());
        qDebug() << "status value: " << status << "+++++++++++++";
        if (status == libvlc_media_parsed_status_skipped || status == libvlc_media_parsed_status_done)
        {
            libvlc_media_track_t** tracks = nullptr;
            unsigned int track_count = libvlc_media_tracks_get(vlc_engine->media_.get(), &tracks);
            qDebug() << "track_count value" << track_count << "++++++++++++++";
            if (track_count > 0 && tracks != nullptr)
            {
                is_playable = true;
                libvlc_media_tracks_release(tracks, track_count);
            }
        }
        emit vlc_engine->signal_->TakeMediaParsedStatus(is_playable);
    }

    // public:
    //     VlcEngine() : vlc_instance_(libvlc_new(0, nullptr)), vlc_player_(libvlc_media_player_new(vlc_instance_)) {}
    //     ~VlcEngine()
    //     {
    //         libvlc_media_player_stop(this->vlc_player_);
    //         libvlc_media_player_release(this->vlc_player_);
    //         libvlc_release(this->vlc_instance_);
    //     }

    // private:
    //     // 创建vlc引擎实例
    //     libvlc_instance_t* vlc_instance_ = nullptr;
    //     // 媒体文件对象
    //     libvlc_media_t* media_ = nullptr;
    //     // 播放器对象, 用于控制播放、暂停、停止、音量以及绑定渲染窗口
    //     libvlc_media_player_t* vlc_player_ = nullptr;
};
