/*
 * Copyright (c) 2019-2026 WangBin <wbsecg1 at gmail.com>
 * AI participated
 */
#include "mdk/c/Player.h"
#include "mdk/c/MediaInfo.h"
#include "mdk/c/AudioFrame.h"
#include "mdk/c/VideoFrame.h"
#include "mdk/ColorSpace.h"
#include "mdk/Player.h"
#include "mdk/MediaInfo.h"
#include "mdk/AudioFrame.h"
#include "mdk/VideoFrame.h"
#include "mdk/RenderAPI.h"
#include "MediaInfoInternal.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>

using namespace std;
using namespace MDK_NS;

extern mdkAudioFrameAPI* MDK_AudioFrame_toC(const AudioFrame& frame);
extern AudioFrame MDK_AudioFrame_fromC(mdkAudioFrameAPI* p);
extern mdkVideoFrameAPI* MDK_VideoFrame_toC(const VideoFrame& frame);
extern VideoFrame MDK_VideoFrame_fromC(mdkVideoFrameAPI* p);
extern unique_ptr<RenderAPI> from_c(MDK_RenderAPI type, const void* data);
extern ColorSpace kColorSpaceMap[];

static inline MediaType fromC(MDK_MediaType t)
{
    switch (t) {
    case MDK_MediaType_Video: return MediaType::Video;
    case MDK_MediaType_Audio: return MediaType::Audio;
    case MDK_MediaType_Subtitle: return MediaType::Subtitle;
    default: return MediaType::Unknown;
    }
}

struct mdkPlayer : Player{
    MediaInfoInternal media_info;
};

extern "C" {

void MDK_Player_setMute(mdkPlayer* p, bool value)
{
    p->setMute(value);
}

void MDK_Player_setVolume(mdkPlayer* p, float value)
{
    p->setVolume(value);
}

void MDK_Player_setChannelVolume(mdkPlayer* p, float value, int channel)
{
    p->setVolume(value, channel);
}

void MDK_Player_setMedia(mdkPlayer* p, const char* url)
{
    p->setMedia(url);
}

void MDK_Player_setMediaForType(mdkPlayer* p, const char* url, MDK_MediaType type)
{
    p->setMedia(url, fromC(type));
}

const char* MDK_Player_url(mdkPlayer* p)
{
    return p->url();
}

void MDK_Player_setPreloadImmediately(mdkPlayer* p, bool value)
{
    p->setPreloadImmediately(value);
}

void MDK_Player_setNextMedia(mdkPlayer* p, const char* url, int64_t startPosition, MDKSeekFlag flag)
{
    p->setNextMedia(url, startPosition, SeekFlag(flag));
}

void MDK_Player_currentMediaChanged(mdkPlayer* p, mdkCurrentMediaChangedCallback cb)
{
    if (!cb.opaque) {
        p->currentMediaChanged(nullptr);
        return;
    }
    p->currentMediaChanged([cb]{
        cb.cb(cb.opaque);
    });
}

void MDK_Player_setAudioBackends(mdkPlayer* p, const char** names)
{
    if (!names) // TODO: default
        return;
    vector<string> s;
    while (*names) {
        s.emplace_back(*names++);
    }
    p->setAudioBackends(s);
}

void MDK_Player_setDecoders(mdkPlayer* p, MDK_MediaType type, const char* names[])
{
    if (!names) // TODO: default
        return;
    vector<string> s;
    while (*names) {
        s.emplace_back(*names++);
    }
    p->setDecoders(fromC(type), s);
}

void MDK_Player_setAudioDecoders(mdkPlayer* p, const char** names)
{
    MDK_Player_setDecoders(p, MDK_MediaType_Audio, names);
}

void MDK_Player_setVideoDecoders(mdkPlayer* p, const char* names[])
{
    MDK_Player_setDecoders(p, MDK_MediaType_Video, names);
}

void MDK_Player_setTimeout(mdkPlayer* p, int64_t value, mdkTimeoutCallback cb)
{
    if (!cb.opaque) {
        p->setTimeout(value, nullptr);
        return;
    }
    p->setTimeout(value, [cb](int64_t ms){
        return cb.cb(ms, cb.opaque);
    });
}

void MDK_Player_prepare(mdkPlayer* p, int64_t startPosition, mdkPrepareCallback cb, MDKSeekFlag flag)
{
    if (!cb.opaque) {
        p->prepare(startPosition, nullptr, SeekFlag(flag));
        return;
    }
    p->prepare(startPosition, [cb](int64_t position, bool* boost){
        return cb.cb(position, boost, cb.opaque);
    }, SeekFlag(flag));
}

const mdkMediaInfo* MDK_Player_mediaInfo(mdkPlayer* p)
{
    MediaInfoToC(p->mediaInfo(), &p->media_info);
    return &p->media_info.info;
}

void MDK_Player_setState(mdkPlayer* p, MDK_State value)
{
    p->set(State(value));
}

MDK_State MDK_Player_state(mdkPlayer* p)
{
    return (MDK_State)p->state();
}

void MDK_Player_onStateChanged(mdkPlayer* p, mdkStateChangedCallback cb)
{
    if (!cb.opaque) {
        p->onStateChanged(nullptr);
        return;
    }
    p->onStateChanged([cb](State value){
        return cb.cb(MDK_State(value), cb.opaque);
    });
}

bool MDK_Player_waitFor(mdkPlayer* p, MDK_State value, long timeout)
{
    return p->waitFor(State(value), timeout);
}

MDK_MediaStatus MDK_Player_mediaStatus(mdkPlayer* p)
{
    return (MDK_MediaStatus)p->mediaStatus();
}

void MDK_Player_onMediaStatusChanged(mdkPlayer* p, mdkMediaStatusChangedCallback cb)
{
    if (!cb.opaque) {
        p->onMediaStatus(nullptr);
        return;
    }
    p->onMediaStatus([cb](MediaStatus old, MediaStatus value){
        return cb.cb(MDK_MediaStatus(value), cb.opaque);
    });
}

void MDK_Player_onMediaStatus(mdkPlayer* p, mdkMediaStatusCallback cb, MDK_CallbackToken* token)
{
    if (!cb.opaque) {
        p->onMediaStatus(nullptr, token);
        return;
    }
    p->onMediaStatus([cb](MediaStatus old, MediaStatus value){
        return cb.cb(MDK_MediaStatus(old), MDK_MediaStatus(value), cb.opaque);
    }, token);
}

void MDK_Player_updateNativeSurface(mdkPlayer* p, void* win, int width, int height, MDK_SurfaceType type)
{
    p->updateNativeSurface(win, width, height, Player::SurfaceType(type));
}

void MDK_Player_createSurface(mdkPlayer* p, void* nativeHandle, MDK_SurfaceType type)
{
    p->createSurface(nativeHandle, Player::SurfaceType(type));
}

void MDK_Player_updateNativeSurface2(mdkPlayer* p, const mdkNativeSurface* surface, int width, int height, MDK_SurfaceType type)
{
    if (surface)
        p->updateNativeSurface(Player::NativeSurface{.window = surface->window, .display = surface->display},
                               width, height, Player::SurfaceType(type));
}

void MDK_Player_createSurface2(mdkPlayer* p, const mdkNativeSurface* surface, MDK_SurfaceType type)
{
    if (!surface) {
        p->createSurface(nullptr, Player::SurfaceType(type));
        return;
    }
    p->createSurface(Player::NativeSurface{
        .window = surface->window,
        .display = surface->display,
    }, Player::SurfaceType(type));
}

void MDK_Player_resizeSurface(mdkPlayer* p, int w, int h)
{
    p->resizeSurface(w, h);
}

void MDK_Player_showSurface(mdkPlayer* p)
{
    p->showSurface();
}

void MDK_Player_getVideoFrame(mdkPlayer* p, mdkVideoFrameAPI* frame, void* vo_opaque);

void MDK_Player_setVideoSurfaceSize(mdkPlayer* p, int width, int height, void* vo_opaque)
{
    p->setVideoSurfaceSize(width, height, vo_opaque);
}

void MDK_Player_setVideoViewport(mdkPlayer* p, float x, float y, float w, float h, void* vo_opaque)
{
    p->setVideoViewport(x, y, w, h, vo_opaque);
}

void MDK_Player_setAspectRatio(mdkPlayer* p, float value, void* vo_opaque)
{
    p->setAspectRatio(value, vo_opaque);
}

void MDK_Player_rotate(mdkPlayer* p, int degree, void* vo_opaque)
{
    p->rotate(degree, vo_opaque);
}

void MDK_Player_scale(mdkPlayer* p, float x, float y, void* vo_opaque)
{
    p->scale(x, y, vo_opaque);
}

void MDK_Player_setRenderAPI(mdkPlayer* p, const mdkRenderAPI* api, void* vo_opaque)
{
    if (!api) {
        clog << "setRenderAPI requires a RenderAPI descriptor" << endl;
        return;
    }
    const auto type = *reinterpret_cast<const MDK_RenderAPI*>(api);
    const auto render_api = from_c(type, api);
    if (!render_api) {
        clog << "Unsupported RenderAPI type " << (type & 0xffff) << endl;
        return;
    }
    p->setRenderAPI(render_api.get(), vo_opaque);
}

mdkRenderAPI* MDK_Player_renderAPI(mdkPlayer* p, void* vo_opaque)
{
    return reinterpret_cast<mdkRenderAPI*>(p->renderAPI(vo_opaque));
}

double MDK_Player_renderVideo(mdkPlayer* p, void* vo_opaque)
{
    return p->renderVideo(vo_opaque);
}

void MDK_Player_setBackgroundColor(mdkPlayer* p, float r, float g, float b, float a, void* vo_opaque)
{
    p->setBackgroundColor(r, g, b, a, vo_opaque);
}

void MDK_Player_setRenderCallback(mdkPlayer* p, mdkRenderCallback cb)
{
    if (!cb.opaque) {
        p->setRenderCallback(nullptr);
        return;
    }
    p->setRenderCallback([cb](void* vo_opaque){
        cb.cb(vo_opaque, cb.opaque);
    });
}

void MDK_Player_onVideo(mdkPlayer* p, mdkVideoCallback cb)
{
    if (!cb.opaque) {
        p->onFrame<VideoFrame>(nullptr);
        return;
    }
    p->onFrame<VideoFrame>([cb](VideoFrame& frame, int track){
        auto f = MDK_VideoFrame_toC(frame);
        auto f0 = f;
        auto ret = cb.cb(&f, track, cb.opaque);
        if (f != f0) {
            frame = MDK_VideoFrame_fromC(f);
            mdkVideoFrameAPI_delete(&f);
        }
        mdkVideoFrameAPI_delete(&f0);
        return ret;
    });
}

void MDK_Player_onAudio(mdkPlayer* p, mdkAudioCallback cb)
{
    if (!cb.opaque) {
        p->onFrame<AudioFrame>(nullptr);
        return;
    }
    p->onFrame<AudioFrame>([cb](AudioFrame& frame, int track){
        auto f = MDK_AudioFrame_toC(frame);
        auto f0 = f;
        auto ret = cb.cb(&f, track, cb.opaque);
        if (f != f0) {
            frame = MDK_AudioFrame_fromC(f);
            mdkAudioFrameAPI_delete(&f);
        }
        mdkAudioFrameAPI_delete(&f0);
        return ret;
    });
}

int64_t MDK_Player_position(mdkPlayer* p)
{
    return p->position();
}

bool MDK_Player_seekWithFlags(mdkPlayer* p, int64_t pos, MDK_SeekFlag flags, mdkSeekCallback cb)
{
    if (!cb.opaque) {
        return p->seek(pos, SeekFlag(flags), nullptr);
    }
    return p->seek(pos, SeekFlag(flags), [cb](int64_t value){
        cb.cb(value, cb.opaque);
    });
}

bool MDK_Player_seek(mdkPlayer* p, int64_t pos, mdkSeekCallback cb)
{
    return MDK_Player_seekWithFlags(p, pos, MDK_SeekFlag_Default, cb);
}

void MDK_Player_setPlaybackRate(mdkPlayer* p, float value)
{
    p->setPlaybackRate(value);
}

float MDK_Player_playbackRate(mdkPlayer* p)
{
    return p->playbackRate();
}

int64_t MDK_Player_buffered(mdkPlayer* p, int64_t* bytes)
{
    return p->buffered(bytes);
}

void MDK_Player_setBufferRange(mdkPlayer* p, int64_t minMs, int64_t maxMs, bool drop)
{
    p->setBufferRange(minMs, maxMs, drop);
}

void MDK_Player_switchBitrate(mdkPlayer* p, const char* url, int64_t delay, SwitchBitrateCallback cb)
{
    if (!cb.opaque) {
        p->switchBitrate(url, delay, nullptr);
        return;
    }
    p->switchBitrate(url, delay, [cb](bool value){
        cb.cb(value, cb.opaque);
    });
}

bool MDK_Player_switchBitrateSingleConnection(mdkPlayer* p, const char *url, SwitchBitrateCallback cb)
{
    if (!cb.opaque) {
        return p->switchBitrateSingleConnection(url, nullptr);
    }
    return p->switchBitrateSingleConnection(url, [cb](bool value){
        cb.cb(value, cb.opaque);
    });
}

void MDK_Player_onEvent(mdkPlayer* p, mdkMediaEventCallback cb, MDK_CallbackToken* token)
{
    if (!cb.opaque) {
        p->onEvent(nullptr, token);
        return;
    }
    p->onEvent([cb](const MediaEvent& e){
        mdkMediaEvent me{};
        me.error = e.error;
        me.category = e.category.data();
        me.detail = e.detail.data();
        me.decoder.stream = e.decoder.stream;
        me.video.width = e.video.width;
        me.video.height = e.video.height;
        return cb.cb(&me, cb.opaque);
    }, token);
}

void MDK_Player_snapshot(mdkPlayer* p, mdkSnapshotRequest* request, mdkSnapshotCallback cb, void* vo_opaque)
{
    assert(cb.cb && "mdkSnapshotCallback.cb can not be null");
    Player::SnapshotRequest r;
    r.width = request->width;
    r.height = request->height;
    r.stride = request->stride;
    r.subtitle = request->subtitle;
    if (request->data)
        r.buf = make_shared<Buffer2DView>(request->stride, request->height, request->data);
    p->snapshot(&r, [cb](const Player::SnapshotRequest* req, double frameTime){
        if (!req) {
            cb.cb(nullptr, frameTime, cb.opaque);
            return string();
        }
        mdkSnapshotRequest q;
        q.data = (uint8_t*)req->buf->constData();
        q.width = req->width;
        q.height = req->height;
        q.stride = req->stride;
        q.subtitle = req->subtitle;
        auto filec = cb.cb(&q, frameTime, cb.opaque);
        if (!filec)
            return string();
        string file(filec);
        free(filec);
        return file;
    }, vo_opaque);
}

void MDK_Player_setProperty(mdkPlayer* p, const char* key, const char* value)
{
    p->setProperty(key, value);
}

const char* MDK_Player_getProperty(mdkPlayer* p, const char* key)
{
    const auto& value = p->property(key);
    if (value.empty())
        return nullptr;
    return value.data();
}

void MDK_Player_record(mdkPlayer* p, const char* url, const char* format)
{
    p->record(url, format);
}

void MDK_Player_setLoopRange(mdkPlayer* p, int count, int64_t a, int64_t b)
{
    p->setLoop(count);
    p->setRange(a, b);
}

void MDK_Player_onLoop(mdkPlayer* p, mdkLoopCallback cb, MDK_CallbackToken* token)
{
    if (!cb.opaque) {
        p->onLoop(nullptr, token);
        return;
    }
    p->onLoop([cb](int count){
        cb.cb(count, cb.opaque);
    }, token);
}

void MDK_Player_setLoop(mdkPlayer* p, int count)
{
    p->setLoop(count);
}

void MDK_Player_setRange(mdkPlayer* p, int64_t a, int64_t b)
{
    p->setRange(a, b);
}

void MDK_Player_mapPoint(mdkPlayer* p, MDK_MapDirection dir, float* x, float* y, float* z, void* vo_opaque)
{
    p->mapPoint(Player::MapDirection(dir), x, y, z, vo_opaque);
}

void MDK_Player_setPointMap(mdkPlayer* p, const float* videoRoi, const float* viewRoi, int count, void* vo_opaque)
{
    p->setPointMap(videoRoi, viewRoi, count, vo_opaque);
}

void MDK_Player_onSync(mdkPlayer* p, mdkSyncCallback cb, int minInterval)
{
    if (!cb.opaque) {
        p->onSync(nullptr, minInterval);
        return;
    }
    p->onSync([cb]{
        return cb.cb(cb.opaque);
    }, minInterval);
}

void MDK_Player_setVideoEffect(mdkPlayer* p, MDK_VideoEffect effect, const float* values, void* vo_opaque)
{
    p->set(VideoEffect(effect), *values, vo_opaque);
}

void MDK_Player_setColorSpace(mdkPlayer* p, MDK_ColorSpace value, void* vo_opaque)
{
    p->set(kColorSpaceMap[(int)value], vo_opaque);
}

void MDK_Player_setMaxLuma(mdkPlayer* p, float nits, void* vo_opaque)
{
    p->setMaxLuma(nits, vo_opaque);
}

void MDK_Player_setVideoLayers(mdkPlayer* p, MDK_VideoLayers layers, void* vo_opaque)
{
    p->setLayers(VideoLayers(layers), vo_opaque);
}

void MDK_Player_setActiveTracks(mdkPlayer* p, MDK_MediaType type, const int* tracks, size_t count)
{
    set<int> t;
    for (int i = 0; i < count; ++i)
        t.insert(tracks[i]);
    p->setActiveTracks(fromC(type), t);
}

void MDK_Player_setFrameRate(mdkPlayer* p, float value)
{
    p->setFrameRate(value);
}

void MDK_Player_enqueueVideo(mdkPlayer* p, mdkVideoFrameAPI* frame, void* vo_opaque)
{
    p->enqueue(MDK_VideoFrame_fromC(frame), vo_opaque);
}

int MDK_Player_bufferedTimeRanges(mdkPlayer* p, int64_t* t, int count)
{
    const auto ranges = p->bufferedTimeRanges();
    if (t && !ranges.empty()) {
        count = std::min<int>(count, ranges.size());
        static_assert(sizeof(TimeRange) == 2*sizeof(int64_t));
        memcpy(t, &ranges[0], count * sizeof(TimeRange));
    }
    return (int)ranges.size();
}

bool MDK_Player_appendBuffer(mdkPlayer* p, const uint8_t* data, size_t size, int options)
{
    return p->appendBuffer(data, size, options);
}

void MDK_Player_subtitleText(mdkPlayer* p, double time, int style, mdkSubtitleCallback cb)
{
    const auto s = p->subtitleText(time, style);
    cb.cb(s.empty() ? nullptr : s.data(), cb.opaque);
}

void MDK_Player_setAudioMix(struct mdkPlayer* p, const float* mat, int rows, int cols)
{
    p->setAudioMix(mat, rows, cols);
}

void MDK_Player_onSubtitleText(struct mdkPlayer* p, mdkSubtitleCallback cb, bool plainText, MDK_CallbackToken* token)
{
    if (!cb.opaque) {
        p->onSubtitleText(nullptr, plainText);
        return;
    }
    p->onSubtitleText([cb](double start, double end, const std::vector<std::string>& text){
        vector<const char*> s;
        s.reserve(text.size());
        for (const auto& t : text)
            s.push_back(t.data());
        cb.cb2(start, end, s.empty() ? nullptr : s.data(), s.size(), cb.opaque);
    }, plainText);
}

const mdkPlayerAPI* mdkPlayerAPI_new()
{
    mdkPlayerAPI* p = new mdkPlayerAPI();
    p->size = sizeof(mdkPlayerAPI);
    p->object = new mdkPlayer();
#define SET_API(FN) p->FN = MDK_Player_##FN
    SET_API(setMute);
    SET_API(setVolume);
    SET_API(setChannelVolume);
    SET_API(setMedia);
    SET_API(setMediaForType);
    SET_API(url);
    SET_API(setPreloadImmediately);
    SET_API(setNextMedia);
    SET_API(currentMediaChanged);
    SET_API(setAudioBackends);
    SET_API(setAudioDecoders);
    SET_API(setVideoDecoders);
    SET_API(setTimeout);
    SET_API(prepare);
    SET_API(mediaInfo);
    SET_API(setState);
    SET_API(state);
    SET_API(onStateChanged);
    SET_API(waitFor);
    SET_API(mediaStatus);
    SET_API(onMediaStatusChanged);
    SET_API(onMediaStatus);
    SET_API(updateNativeSurface);
    SET_API(createSurface);
    SET_API(resizeSurface);
    SET_API(showSurface);
    //SET_API(getVideoFrame);
    SET_API(setVideoSurfaceSize);
    SET_API(setVideoViewport);
    SET_API(setAspectRatio);
    SET_API(rotate);
    SET_API(scale);
    SET_API(renderVideo);
    SET_API(setBackgroundColor);
    SET_API(setRenderCallback);
    SET_API(position);
    SET_API(seekWithFlags);
    SET_API(seek);
    SET_API(setPlaybackRate);
    SET_API(playbackRate);
    SET_API(buffered);
    SET_API(setBufferRange);
    SET_API(switchBitrate);
    SET_API(switchBitrateSingleConnection);
    SET_API(onEvent);
    SET_API(snapshot);
    SET_API(setProperty);
    SET_API(getProperty);
    SET_API(record);
    SET_API(setLoopRange);
    SET_API(setLoop);
    SET_API(onLoop);
    SET_API(setRange);
    SET_API(setRenderAPI);
    SET_API(renderAPI);
    SET_API(onVideo);
    SET_API(onAudio);
    SET_API(mapPoint);
    SET_API(onSync);
    SET_API(setVideoEffect);
    SET_API(setActiveTracks);
    SET_API(setDecoders);
    SET_API(setFrameRate);
    SET_API(setPointMap);
    SET_API(setColorSpace);
    SET_API(enqueueVideo);
    SET_API(bufferedTimeRanges);
    SET_API(appendBuffer);
    SET_API(subtitleText);
    SET_API(setAudioMix);
    SET_API(onSubtitleText);
    SET_API(setVideoLayers);
    SET_API(setMaxLuma);
    SET_API(updateNativeSurface2);
    SET_API(createSurface2);
#undef SET_API
    return p;
}

void mdkPlayerAPI_delete(const mdkPlayerAPI** pp)
{
    mdkPlayerAPI_reset(pp, true);
}

void mdkPlayerAPI_reset(const struct mdkPlayerAPI** pp, bool release)
{
    if (!pp || !*pp)
        return;
    auto p = (*pp)->object;
// reset callbacks to avoid accessing mdkPlayer.media_info in callbacks, media_info is destroyed before abi Player, reset callbacks in ~Player() is too late
    p->setRenderCallback(nullptr);
    p->onMediaStatus(nullptr);
    p->onStateChanged(nullptr);
    p->onEvent(nullptr);
    p->onFrame<VideoFrame>(nullptr);
    p->setTimeout(0, nullptr);
    p->onLoop(nullptr);
    p->onSync(nullptr);
    if (release) {
        delete p;
        delete *pp;
    }
    *pp = nullptr;
}

void MDK_foreignGLContextDestroyed()
{
    Player::foreignGLContextDestroyed();
}

} // extern "C"
