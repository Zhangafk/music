#include "AudioManager.h"
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#include <QDebug>
#include <QFileInfo>
#include <windows.h>
#include <mmsystem.h>
#include <cmath>

#pragma comment(lib, "winmm.lib")

class AudioManagerPrivate {
public:
    AudioManagerPrivate() 
        : hWaveOut(NULL)
        , pWaveHeaders(NULL)
        , currentBuffer(0)
        , bufferCount(4)
        , bufferFrames(4096)
        , isPlaying(false)
        , isPaused(false)
        , volume(70)
        , currentPosition(0.0)
        , duration(0.0)
        , channels(2)
        , sampleRate(44100)
        , bitsPerSample(16)
        , pFileData(NULL)
        , fileSize(0)
        , pDecodedPCM(NULL)
        , decodedSize(0)
        , decodedOffset(0)
        , isMP3(false)
    {
        memset(&format, 0, sizeof(WAVEFORMATEX));
        mp3dec_init(&mp3Decoder);
    }
    
    ~AudioManagerPrivate() {
        cleanup();
    }
    
    void cleanup() {
        if (hWaveOut) {
            waveOutReset(hWaveOut);
            if (pWaveHeaders) {
                for (int i = 0; i < bufferCount; i++) {
                    if (pWaveHeaders[i].dwFlags & WHDR_PREPARED) {
                        waveOutUnprepareHeader(hWaveOut, &pWaveHeaders[i], sizeof(WAVEHDR));
                    }
                    if (pWaveHeaders[i].lpData) {
                        delete[] pWaveHeaders[i].lpData;
                    }
                }
                free(pWaveHeaders);
                pWaveHeaders = NULL;
            }
            waveOutClose(hWaveOut);
            hWaveOut = NULL;
        }
        
        if (pFileData) {
            delete[] pFileData;
            pFileData = NULL;
        }
        
        if (pDecodedPCM) {
            delete[] pDecodedPCM;
            pDecodedPCM = NULL;
        }
    }
    
    HWAVEOUT hWaveOut;
    WAVEHDR* pWaveHeaders;
    int currentBuffer;
    int bufferCount;
    int bufferFrames;
    bool isPlaying;
    bool isPaused;
    int volume;
    double currentPosition;
    double duration;
    WAVEFORMATEX format;
    int channels;
    int sampleRate;
    int bitsPerSample;
    unsigned char* pFileData;
    long fileSize;
    
    // Decoded audio data
    short* pDecodedPCM;      // Decoded PCM data (16-bit signed)
    long decodedSize;         // Size in bytes
    long decodedOffset;       // Current read position in samples
    
    // MP3 decoder state
    mp3dec_t mp3Decoder;
    bool isMP3;
    long mp3StreamPosition;   // Current position in MP3 stream (bytes)
};

AudioManager::AudioManager(QObject *parent)
    : QObject(parent), d(new AudioManagerPrivate()) {
    
    // 初始化所有成员变量
    d->hWaveOut = NULL;
    d->pWaveHeaders = nullptr;
    d->currentBuffer = 0;
    d->bufferCount = 4;  // 使用4个缓冲区
    d->bufferFrames = 4096;  // 每个缓冲区4096帧
    d->isPlaying = false;
    d->isPaused = false;
    d->volume = 70;  // 默认音量70%
    d->currentPosition = 0.0;
    d->duration = 0.0;
    d->channels = 0;
    d->sampleRate = 0;
    d->bitsPerSample = 16;
    d->pFileData = nullptr;
    d->fileSize = 0;
    d->pDecodedPCM = nullptr;
    d->decodedSize = 0;
    d->decodedOffset = 0;
    d->isMP3 = false;
    d->mp3StreamPosition = -1;  // -1 表示尚未开始
    
    qDebug() << "[AudioManager] 初始化完成 (Windows Multimedia + minimp3)";
}

AudioManager::~AudioManager() {
    stop();
    delete d;
}

void AudioManager::playFile(const QString &filePath) {
    qDebug() << "[AudioManager] ========== playFile() 开始 ==========";
    qDebug() << "[AudioManager] 文件路径:" << filePath;
    
    if (filePath.isEmpty()) {
        emit errorOccurred("文件路径为空");
        return;
    }
    
    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists()) {
        emit errorOccurred("文件不存在: " + filePath);
        return;
    }
    
    qDebug() << "[AudioManager] ✓ 文件存在，大小:" << fileInfo.size() << "字节";
    
    stop();
    
    FILE* file = _wfopen(filePath.toStdWString().c_str(), L"rb");
    if (!file) {
        emit errorOccurred("无法打开文件: " + fileInfo.fileName());
        return;
    }
    
    qDebug() << "[AudioManager] ✓ 文件已打开";
    
    fseek(file, 0, SEEK_END);
    d->fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    d->pFileData = new unsigned char[d->fileSize];
    fread(d->pFileData, 1, d->fileSize, file);
    fclose(file);
    
    m_currentFile = filePath;
    
    // 重置MP3流位置
    d->mp3StreamPosition = -1;  // 标记需要重新初始化解码器
    d->decodedOffset = 0;
    
    qDebug() << "[AudioManager] ✓ 文件已读取到内存，大小:" << d->fileSize << "字节";
    
    // Detect file type and decode if necessary
    QString suffix = fileInfo.suffix().toLower();
    d->isMP3 = (suffix == "mp3") || 
                (d->fileSize >= 2 && d->pFileData[0] == 0xFF && ((d->pFileData[1] & 0xE0) == 0xE0));
    
    qDebug() << "[AudioManager] 检测格式:" << (d->isMP3 ? "MP3" : suffix.toUpper());
    
    if (d->isMP3) {
        qDebug() << "[AudioManager] → 开始解码MP3...";
        decodeMP3ToPCM();
        qDebug() << "[AudioManager] ✓ MP3解码完成";
    } else {
        qDebug() << "[AudioManager] → 设置WAV格式...";
        setupWAVFormat();
        qDebug() << "[AudioManager] ✓ WAV格式设置完成";
    }
    
    emit durationChanged(d->duration);
    emit fileChanged(filePath);
    
    qDebug() << "[AudioManager] → 打开音频设备...";
    setupWaveDevice();
    
    if (!d->hWaveOut) {
        qDebug() << "[AudioManager] ❌ 严重错误：音频设备未能打开！";
        emit errorOccurred("音频设备打开失败 - 无法播放此文件");
        return;  // ⚠️ 不要继续调用play()
    }
    
    qDebug() << "[AudioManager] ✓ 音频设备已打开";
    
    qDebug() << "[AudioManager] → 开始播放...";
    play();
    
    qDebug() << "[AudioManager] ========== playFile() 完成 ==========";
    qDebug() << "[AudioManager] 播放状态:" << (d->isPlaying ? "播放中" : "未播放")
             << "(时长:" << d->duration << "秒," << (d->isMP3 ? "MP3" : "WAV") << ")";
}

void AudioManager::decodeMP3ToPCM() {
    if (!d || !d->pFileData) return;
    
    mp3dec_frame_info_t info;
    const unsigned char* mp3Data = d->pFileData;
    int mp3Bytes = d->fileSize;
    
    // Decode first frame to get format info
    short pcmBuf[MINIMP3_MAX_SAMPLES_PER_FRAME];
    int samples = mp3dec_decode_frame(&d->mp3Decoder, mp3Data, mp3Bytes, pcmBuf, &info);
    
    if (samples <= 0) {
        qWarning() << "[AudioManager] MP3 解码失败，尝试作为 PCM 播放";
        d->isMP3 = false;
        setupWAVFormat();
        return;
    }
    
    d->channels = info.channels > 0 ? info.channels : 2;
    d->sampleRate = info.hz > 0 ? info.hz : 44100;
    d->bitsPerSample = 16;  // Always output 16-bit PCM
    
    // Setup WAVE format for decoded PCM
    d->format.wFormatTag = WAVE_FORMAT_PCM;
    d->format.nChannels = d->channels;
    d->format.nSamplesPerSec = d->sampleRate;
    d->format.nAvgBytesPerSec = d->sampleRate * d->channels * (d->bitsPerSample / 8);
    d->format.nBlockAlign = d->channels * (d->bitsPerSample / 8);
    d->format.wBitsPerSample = d->bitsPerSample;
    d->format.cbSize = 0;
    
    // Estimate total duration based on bitrate
    // Approximate: assume average MP3 bitrate of 128kbps
    int avgBitrate = 128000;
    double durationEstimate = (double)d->fileSize * 8 / avgBitrate;
    d->duration = durationEstimate > 0 ? durationEstimate : 240.0;
    
    // Allocate buffer for decoded PCM (pre-decode entire file or use streaming)
    // For simplicity, we'll decode on-demand during playback
    d->decodedSize = 0;
    d->decodedOffset = 0;
    d->pDecodedPCM = nullptr;  // Will decode as needed
    
    qDebug() << "[AudioManager] MP3 文件解码参数:"
             << "- 频道:" << d->channels
             << "- 采样率:" << d->sampleRate
             << "- 预估时长:" << d->duration << "秒";
}

void AudioManager::setupWAVFormat() {
    if (!d || !d->pFileData) return;
    
    if (d->fileSize >= 44 && memcmp(d->pFileData, "RIFF", 4) == 0 &&
        memcmp(d->pFileData + 8, "WAVE", 4) == 0) {
        // Valid WAV file - parse header
        memcpy(&d->format, d->pFileData + 20, sizeof(WAVEFORMATEX));
        d->channels = d->format.nChannels;
        d->sampleRate = d->format.nSamplesPerSec;
        d->bitsPerSample = d->format.wBitsPerSample;
        
        // Find data chunk
        for (int i = 12; i < d->fileSize - 8; i++) {
            if (memcmp(d->pFileData + i, "data", 4) == 0) {
                long dataOffset = i + 8;
                long dataSize = *(long*)(d->pFileData + i + 4);
                
                // Calculate duration
                int bytesPerFrame = d->channels * (d->bitsPerSample / 8);
                if (bytesPerFrame > 0 && d->sampleRate > 0) {
                    d->duration = (double)dataSize / bytesPerFrame / d->sampleRate;
                } else {
                    d->duration = 240.0;
                }
                
                // Store decoded data pointer (for WAV, it's just the raw PCM)
                d->decodedSize = dataSize;
                d->decodedOffset = 0;
                d->pDecodedPCM = (short*)(d->pFileData + dataOffset);
                
                break;
            }
        }
        
        qDebug() << "[AudioManager] WAV 文件:"
                 << "- 频道:" << d->channels
                 << "- 采样率:" << d->sampleRate
                 << "- 时长:" << d->duration << "秒";
    } else {
        // Unknown format - try default settings
        d->channels = 2;
        d->sampleRate = 44100;
        d->bitsPerSample = 16;
        d->format.wFormatTag = WAVE_FORMAT_PCM;
        d->format.nChannels = d->channels;
        d->format.nSamplesPerSec = d->sampleRate;
        d->format.nAvgBytesPerSec = d->sampleRate * d->channels * (d->bitsPerSample / 8);
        d->format.nBlockAlign = d->channels * (d->bitsPerSample / 8);
        d->format.wBitsPerSample = d->bitsPerSample;
        d->format.cbSize = 0;
        
        d->duration = 240.0;  // Default
        d->decodedSize = d->fileSize;
        d->decodedOffset = 0;
        d->pDecodedPCM = (short*)d->pFileData;
        
        qDebug() << "[AudioManager] 未知格式，使用默认 PCM 设置";
    }
}

void AudioManager::setupWaveDevice() {
    if (!d || !d->pFileData) {
        qDebug() << "[AudioManager] setupWaveDevice() 失败：数据为空";
        return;
    }
    
    qDebug() << "[AudioManager] setupWaveDevice() 开始...";
    qDebug() << "   音频格式参数:";
    qDebug() << "     - 格式标签:" << d->format.wFormatTag;
    qDebug() << "     - 频道数:" << d->format.nChannels;
    qDebug() << "     - 采样率:" << d->format.nSamplesPerSec << "Hz";
    qDebug() << "     - 位深度:" << d->format.wBitsPerSample;
    qDebug() << "     - 每秒字节:" << d->format.nAvgBytesPerSec;
    
    d->cleanup();
    
    MMRESULT result = waveOutOpen(
        &d->hWaveOut,
        WAVE_MAPPER,
        &d->format,
        (DWORD_PTR)waveOutProc,
        (DWORD_PTR)this,
        CALLBACK_FUNCTION
    );
    
    if (result != MMSYSERR_NOERROR) {
        QString errorMsg;
        switch(result) {
            case MMSYSERR_ALLOCATED: errorMsg = "设备已被分配"; break;
            case MMSYSERR_BADDEVICEID: errorMsg = "设备ID无效"; break;
            case MMSYSERR_NODRIVER: errorMsg = "无音频驱动"; break;
            case MMSYSERR_NOMEM: errorMsg = "内存不足"; break;
            case WAVERR_BADFORMAT: errorMsg = "不支持的音频格式"; break;
            case WAVERR_SYNC: errorMsg = "设备同步错误"; break;
            default: errorMsg = QString("未知错误 (%1)").arg(result);
        }
        
        qWarning() << "[AudioManager] ❌ waveOutOpen 失败！";
        qWarning() << "   错误代码:" << result;
        qWarning() << "   错误原因:" << errorMsg;
        
        emit errorOccurred(QString("无法打开音频设备: %1").arg(errorMsg));
        return;
    }
    
    qDebug() << "[AudioManager] ✓ waveOutOpen 成功，设备句柄:" << d->hWaveOut;
    
    // Allocate wave headers
    d->pWaveHeaders = (WAVEHDR*)malloc(sizeof(WAVEHDR) * d->bufferCount);
    memset(d->pWaveHeaders, 0, sizeof(WAVEHDR) * d->bufferCount);
    
    int bufferSize = d->bufferFrames * d->channels * (d->bitsPerSample / 8);
    
    for (int i = 0; i < d->bufferCount; i++) {
        d->pWaveHeaders[i].lpData = (LPSTR)new char[bufferSize];
        d->pWaveHeaders[i].dwBufferLength = bufferSize;
        d->pWaveHeaders[i].dwUser = (DWORD_PTR)this;
        
        result = waveOutPrepareHeader(d->hWaveOut, &d->pWaveHeaders[i], sizeof(WAVEHDR));
        if (result != MMSYSERR_NOERROR) {
            qWarning() << "[AudioManager] waveOutPrepareHeader 失败:" << result;
        }
    }
    
    d->currentBuffer = 0;
}

void CALLBACK AudioManager::waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2) {
    AudioManager* self = (AudioManager*)dwInstance;
    if (!self || !self->d) return;
    
    static int callbackCount = 0;
    callbackCount++;
    
    switch (uMsg) {
        case WOM_DONE: {
            WAVEHDR* pHdr = (WAVEHDR*)dwParam1;
            
            qDebug() << "[AudioManager] 🔄 回调 #" << callbackCount << " (WOM_DONE)"
                     << "- 缓冲区大小:" << pHdr->dwBufferLength
                     << "- 播放状态:" << (self->d->isPlaying ? "播放中" : "停止")
                     << "- 暂停状态:" << (self->d->isPaused ? "已暂停" : "未暂停");
            
            if (self->d->isPlaying && !self->d->isPaused) {
                self->fillBuffer(pHdr);
                
                MMRESULT result = waveOutWrite(self->d->hWaveOut, pHdr, sizeof(WAVEHDR));
                if (result != MMSYSERR_NOERROR) {
                    qWarning() << "[AudioManager] ❌ waveOutWrite 在回调中失败:" << result;
                } else {
                    // 只每10次回调打印一次，避免日志过多
                    if (callbackCount % 10 == 0) {
                        qDebug() << "[AudioManager] ✓ 回调中waveOutWrite成功 (累计" << callbackCount << "次)";
                    }
                }
                
                // Update position
                int bytesPerFrame = self->d->channels * (self->d->bitsPerSample / 8);
                if (bytesPerFrame > 0) {
                    self->d->currentPosition += (double)pHdr->dwBufferLength / bytesPerFrame / self->d->sampleRate;
                    if (self->d->currentPosition > self->d->duration) {
                        self->d->currentPosition = self->d->duration;
                    }
                    emit self->positionChanged(self->d->currentPosition);
                    
                    // Update internal position for signal consistency
                    self->m_position = self->d->currentPosition;
                }
            }
            break;
        }
        
        case WOM_CLOSE:
        case WOM_OPEN:
            break;
    }
}

void AudioManager::fillBuffer(void* pHdr) {
    if (!d || !pHdr) return;
    
    WAVEHDR* pWaveHeader = (WAVEHDR*)pHdr;
    int bufferSize = pWaveHeader->dwBufferLength;
    
    static int bufferFillCount = 0;
    bufferFillCount++;
    
    qDebug() << "[AudioManager] fillBuffer() #" << bufferFillCount 
             << "- 缓冲区大小:" << bufferSize << "字节"
             << "- 是否MP3:" << d->isMP3
             << "- 解码偏移:" << d->decodedOffset
             << "- 总解码大小:" << d->decodedSize;
    
    memset(pWaveHeader->lpData, 0, bufferSize);  // Start with silence
    
    int bytesBefore = 0;  // 用于检测是否真的填充了数据
    
    if (d->isMP3) {
        // For MP3: decode frames into buffer
        fillBufferFromMP3(pWaveHeader->lpData, bufferSize);
        
        // 检查是否有非零数据（简单检测）
        char* data = pWaveHeader->lpData;
        for (int i = 0; i < bufferSize; i++) {
            if (data[i] != 0) {
                bytesBefore++;
            }
        }
        
        qDebug() << "[AudioManager] MP3填充结果:"
                 << "- 非零字节数:" << bytesBefore << "/" << bufferSize
                 << (bytesBefore > 0 ? "(✓ 有数据)" : "(❌ 全为零/静音!)");
    } else {
        // For WAV/PCM: copy directly from decoded data
        fillBufferFromPCM(pWaveHeader->lpData, bufferSize);
        
        char* data = pWaveHeader->lpData;
        for (int i = 0; i < bufferSize; i++) {
            if (data[i] != 0) {
                bytesBefore++;
            }
        }
        
        qDebug() << "[AudioManager] PCM填充结果:"
                 << "- 非零字节数:" << bytesBefore << "/" << bufferSize
                 << (bytesBefore > 0 ? "(✓ 有数据)" : "(❌ 全为零/静音!)");
    }
    
    // Apply volume
    float volFactor = d->volume / 100.0f;
    qDebug() << "[AudioManager] 音量设置:" << d->volume << "% (" << volFactor << "x)";
    
    if (volFactor < 0.01f) {
        qWarning() << "[AudioManager] ⚠️ 警告：音量几乎为0！(" << volFactor << ")";
    }
    
    if (volFactor != 1.0f && d->bitsPerSample == 16) {
        short* samples = (short*)pWaveHeader->lpData;
        int sampleCount = bufferSize / sizeof(short);
        for (int i = 0; i < sampleCount; i++) {
            samples[i] = (short)(samples[i] * volFactor);
        }
    }
}

void AudioManager::fillBufferFromPCM(char* buffer, int bufferSize) {
    if (!d->pDecodedPCM) return;
    
    int bytesToCopy = bufferSize;
    int currentBytePos = d->decodedOffset * d->channels * sizeof(short);
    int remainingBytes = d->decodedSize - currentBytePos;
    
    if (remainingBytes <= 0) {
        // End of file - stay silent
        return;
    }
    
    if (bytesToCopy > remainingBytes) {
        bytesToCopy = remainingBytes;
    }
    
    memcpy(buffer, (char*)d->pDecodedPCM + currentBytePos, bytesToCopy);
    
    // Update offset
    d->decodedOffset += bytesToCopy / (d->channels * sizeof(short));
}

void AudioManager::fillBufferFromMP3(char* buffer, int bufferSize) {
    if (!d || !d->pFileData) return;
    
    short* samples = (short*)buffer;
    int sampleCount = bufferSize / sizeof(short);
    int bytesFilled = 0;
    
    qDebug() << "[MP3解码] ===== 开始填充缓冲区 ====="
             << "- 需要填充:" << sampleCount << "个样本"
             << "- 文件大小:" << d->fileSize << "字节";
    
    // 使用类成员变量追踪解码位置（不使用static！）
    static const unsigned char* lastMp3Data = nullptr;
    
    // 如果是新文件或首次调用，重新初始化解码器位置
    if (lastMp3Data != d->pFileData || d->mp3StreamPosition < 0) {
        mp3dec_init(&d->mp3Decoder);  // 重置解码器
        
        // 计算应该从哪里开始解码
        if (d->mp3StreamPosition < 0) {
            d->mp3StreamPosition = 0;  // 从头开始
        }
        
        lastMp3Data = d->pFileData;
        
        qDebug() << "[MP3解码] 🔄 重置解码器，从位置" << d->mp3StreamPosition << "开始";
    }
    
    const unsigned char* mp3Data = d->pFileData + d->mp3StreamPosition;
    int mp3BytesRemaining = d->fileSize - d->mp3StreamPosition;
    
    qDebug() << "[MP3解码] 剩余数据:" << mp3BytesRemaining << "字节";
    
    // 解码MP3帧直到填满缓冲区或数据耗尽
    int frameCount = 0;
    while (bytesFilled < sampleCount && mp3BytesRemaining > 4) {  // 至少需要4字节用于同步字检测
        mp3dec_frame_info_t info;
        
        int samplesDecoded = mp3dec_decode_frame(
            &d->mp3Decoder,
            mp3Data,
            mp3BytesRemaining,
            samples + bytesFilled,
            &info
        );
        
        frameCount++;
        
        if (samplesDecoded <= 0) {
            // 解码失败或结束
            if (frameCount == 1 && samplesDecoded <= 0) {
                qWarning() << "[MP3解码] ❌ 首帧解码失败，尝试查找同步字...";
                
                // 尝试找到下一个有效的MP3同步字
                bool foundSync = false;
                for (int i = 1; i < qMin(1024, mp3BytesRemaining); i++) {
                    if ((mp3Data[i] == 0xFF) && ((mp3Data[i+1] & 0xE0) == 0xE0)) {
                        mp3Data += i;
                        mp3BytesRemaining -= i;
                        d->mp3StreamPosition += i;
                        foundSync = true;
                        qDebug() << "[MP3解码] ✓ 找到同步字，偏移+" << i;
                        break;
                    }
                }
                
                if (!foundSync) {
                    qWarning() << "[MP3解码] ❌ 无法找到更多MP3数据";
                    break;  // 结束解码
                }
            } else {
                break;  // 正常结束
            }
        } else {
            // 成功解码一帧
            if (info.frame_bytes > 0) {
                mp3Data += info.frame_bytes;
                mp3BytesRemaining -= info.frame_bytes;
                d->mp3StreamPosition += info.frame_bytes;
            } else {
                // 估算帧大小并跳过
                int estimatedFrameSize = 144 * (d->sampleRate > 0 ? d->sampleRate : 44100) / 
                                          (info.bitrate_kbps > 0 ? info.bitrate_kbps * 1000 : 128000);
                estimatedFrameSize = qMax(estimatedFrameSize, 100);
                
                mp3Data += estimatedFrameSize;
                mp3BytesRemaining -= estimatedFrameSize;
                d->mp3StreamPosition += estimatedFrameSize;
            }
            
            bytesFilled += samplesDecoded * info.channels;
            
            // 更新格式信息（以防变化）
            if (info.channels > 0) d->channels = info.channels;
            if (info.hz > 0) d->sampleRate = info.hz;
            
            // 每10帧打印一次进度
            if (frameCount % 10 == 0) {
                double progress = (double)d->mp3StreamPosition / d->fileSize * 100.0;
                qDebug() << "[MP3解码] 进度:" << QString::number(progress, 'f', 1) << "%"
                         << "- 已解码" << frameCount << "帧"
                         << "- 填充" << bytesFilled << "/" << sampleCount << "样本";
            }
        }
    }
    
    qDebug() << "[MP3解码] ===== 缓冲区填充完成 ====="
             << "- 解码帧数:" << frameCount
             << "- 实际填充:" << bytesFilled << "/" << sampleCount << "样本"
             << (bytesFilled > 0 ? "(✓ 有音频数据!)" : "(❌ 无数据!)")
             << "- 流位置:" << d->mp3StreamPosition << "/" << d->fileSize;
    
    // 如果到达文件末尾
    if (mp3BytesRemaining <= 4 && bytesFilled == 0) {
        qDebug() << "[MP3解码] 🏁 到达文件末尾";
        emit playbackFinished();
    }
}

void AudioManager::play() {
    qDebug() << "[AudioManager] play() 被调用";
    
    if (!d) {
        qDebug() << "[AudioManager] ❌ 错误：d指针为空";
        emit errorOccurred("AudioManager内部数据未初始化");
        return;
    }
    
    if (!d->hWaveOut) {
        qDebug() << "[AudioManager] ❌ 错误：音频设备句柄(hWaveOut)为空";
        qDebug() << "   → 可能原因：waveOutOpen() 失败或未被调用";
        qDebug() << "   → 当前文件:" << m_currentFile;
        qDebug() << "   → 文件大小:" << d->fileSize << "字节";
        qDebug() << "   → 是否MP3:" << d->isMP3;
        qDebug() << "   → 采样率:" << d->sampleRate << "Hz";
        qDebug() << "   -> 频道数:" << d->channels;
        
        emit errorOccurred("音频设备未打开 - 无法播放 (可能原因：格式不支持或设备被占用)");
        return;
    }
    
    qDebug() << "[AudioManager] ✓ 音频设备已就绪，开始播放...";
    
    if (d->isPaused) {
        d->isPaused = false;
        d->isPlaying = true;
        waveOutRestart(d->hWaveOut);
        
        qDebug() << "[AudioManager] 从暂停恢复，重新填充" << d->bufferCount << "个缓冲区";
        for (int i = 0; i < d->bufferCount; i++) {
            fillBuffer(&d->pWaveHeaders[i]);
            
            MMRESULT writeResult = waveOutWrite(d->hWaveOut, &d->pWaveHeaders[i], sizeof(WAVEHDR));
            if (writeResult != MMSYSERR_NOERROR) {
                qWarning() << "[AudioManager] ❌ waveOutWrite 失败（恢复）:" << writeResult;
            } else {
                qDebug() << "[AudioManager] ✓ waveOutWrite 成功（缓冲区#" << i << "）";
            }
        }
    } else if (!d->isPlaying) {
        d->isPlaying = true;
        d->isPaused = false;
        d->currentPosition = 0.0;
        d->decodedOffset = 0;
        
        qDebug() << "[AudioManager] 开始新的播放，填充" << d->bufferCount << "个缓冲区";
        for (int i = 0; i < d->bufferCount; i++) {
            fillBuffer(&d->pWaveHeaders[i]);
            
            MMRESULT writeResult = waveOutWrite(d->hWaveOut, &d->pWaveHeaders[i], sizeof(WAVEHDR));
            if (writeResult != MMSYSERR_NOERROR) {
                qWarning() << "[AudioManager] ❌ waveOutWrite 失败:" << writeResult;
            } else {
                qDebug() << "[AudioManager] ✓ waveOutWrite 成功（缓冲区#" << i << "）";
            }
        }
    } else {
        qDebug() << "[AudioManager] ⚠️ 已经在播放状态，跳过";
    }
    
    m_isPlaying = true;
    emit playbackStateChanged(true);
}

void AudioManager::pause() {
    if (!d || !d->hWaveOut) return;
    
    if (d->isPlaying && !d->isPaused) {
        d->isPaused = true;
        waveOutPause(d->hWaveOut);
        
        m_isPlaying = false;
        emit playbackStateChanged(false);
    }
}

void AudioManager::stop() {
    if (!d) return;
    
    d->cleanup();
    
    bool wasPlaying = d->isPlaying;
    d->isPlaying = false;
    d->isPaused = false;
    d->currentPosition = 0.0;
    
    if (wasPlaying) {
        m_isPlaying = false;
        m_position = 0;
        emit positionChanged(0);
        emit playbackStateChanged(false);
    }
}

void AudioManager::setVolume(int volume) {
    m_volume = qBound(0, volume, 100);
    if (d) {
        d->volume = m_volume;
    }
    emit volumeChanged(m_volume);
}

void AudioManager::seek(qreal positionSeconds) {
    if (!d || !d->isPlaying) return;
    
    d->currentPosition = qBound(0.0, positionSeconds, d->duration);
    m_position = d->currentPosition;
    
    // Convert time to sample offset
    int newOffset = (int)(d->currentPosition * d->sampleRate);
    d->decodedOffset = newOffset;
    
    emit positionChanged(d->currentPosition);
}

void AudioManager::togglePlayPause() {
    if (m_isPlaying) {
        pause();
    } else {
        play();
    }
}
