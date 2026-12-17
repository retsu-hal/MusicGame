#pragma once

#include <xaudio2.h>
#include "Component.h"
#include <string>
#include <unordered_map>
#include <mutex>


class Audio : public Component
{
private:
	static IXAudio2*				m_Xaudio;
	static IXAudio2MasteringVoice*	m_MasteringVoice;
	static IXAudio2SubmixVoice* m_MusicSubmix;		
	static IXAudio2SubmixVoice* m_SeSubmix;			

	IXAudio2SourceVoice*	m_SourceVoice{};
	BYTE*					m_SoundData{};

	int						m_Length{};
	int						m_PlayLength{};

	int 						m_SampleRate{};
	UINT64 				m_BaseSamples{};
	int						m_StartSample{};

	int 						m_Channels{};	// チャンネル数（1=モノラル、2=ステレオ）
	int						m_BitsPerSample{};	// 1サンプルあたりのビット数（16bit）

	// 先読みした WAV の中身
	struct WaveData
	{
		WAVEFORMATEX wfx = {};		// 音の形式
		BYTE* data = nullptr;		// 音のデータ(new[] で作ったもの)
		int   length = 0;			// data のバイト数
	};
	static std::unordered_map<std::string, WaveData> m_Cache;	// [ファイル名] → 先読みした中身
	static std::mutex m_CacheMutex;								// m_Cache の鍵

	static bool ReadWave(const char* FileName, WaveData* out);	// ファイルから読む(どのスレッドから呼んでもいい)

public:
	enum TYPE
	{
		TYPE_MUSIC,		// 曲・BGM
		TYPE_SE,		// タップ音・メニュー音
	};
	static void InitMaster();
	static void UninitMaster();
	static void ApplyVolume();

	using Component::Component;

	void Uninit() override;

	void Load(const char* FileName, TYPE type);
	void Play(bool Loop = false);
	void PlayFrom(double startSec);
	void Pause();
	void Resume();
	double GetPlaybackTime() const;
	double GetLength() const   // 曲の長さ（秒）
	{
		if (m_SampleRate == 0)
			return 0.0;
		return (double)m_PlayLength / m_SampleRate;
	}

	void SetVolume(float volume) { m_SourceVoice->SetVolume(volume); }

	float GetLevel(int count)const;	// 音量レベル（0.0～1.0）を取得

	static void Preload(const char* FileName);	// 先読みしてキャッシュに入れる(ロード画面のワーカーから呼ぶ)
	static void ClearCache();					// 使われなかった先読みを捨てる

};

