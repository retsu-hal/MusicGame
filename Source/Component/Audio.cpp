
#include "main.h"
#include "Audio.h"
#include "Conductor.h"
#include "Settings.h"




IXAudio2*				Audio::m_Xaudio = NULL;
IXAudio2MasteringVoice*	Audio::m_MasteringVoice = NULL;
IXAudio2SubmixVoice* Audio::m_MusicSubmix = NULL;
IXAudio2SubmixVoice* Audio::m_SeSubmix = NULL;		
std::unordered_map<std::string, Audio::WaveData> Audio::m_Cache;
std::mutex Audio::m_CacheMutex;


void Audio::InitMaster()
{
	// COM初期化
	CoInitializeEx(NULL, COINIT_MULTITHREADED);

	// XAudio生成
	XAudio2Create(&m_Xaudio, 0);

	// マスタリングボイス生成
	m_Xaudio->CreateMasteringVoice(&m_MasteringVoice);

	// ★ サブミックスボイス生成（チャンネル数とサンプルレートはマスタリングボイスに合わせる）
	XAUDIO2_VOICE_DETAILS details;
	m_MasteringVoice->GetVoiceDetails(&details);

	m_Xaudio->CreateSubmixVoice(&m_MusicSubmix, details.InputChannels, details.InputSampleRate);
	m_Xaudio->CreateSubmixVoice(&m_SeSubmix, details.InputChannels, details.InputSampleRate);
}


void Audio::UninitMaster()
{
	ClearCache();	// 使われずに残った先読みを捨てる
	m_MusicSubmix->DestroyVoice();		
	m_SeSubmix->DestroyVoice();			
	m_MasteringVoice->DestroyVoice();
	m_Xaudio->Release();
	CoUninitialize();
}

void Audio::ApplyVolume()
{
	m_MasteringVoice->SetVolume(Settings::masterVolume / 100.0f);
	m_MusicSubmix->SetVolume(Settings::musicVolume / 100.0f);
	m_SeSubmix->SetVolume(Settings::seVolume / 100.0f);
}





//==============================================================================
//WAV ファイルを読む(メンバー変数をさわらないので、どのスレッドから呼んでもいい)
//==============================================================================
bool Audio::ReadWave(const char* FileName, WaveData* out)
{
	MMIOINFO mmioinfo = { 0 };
	MMCKINFO riffchunkinfo = { 0 };
	MMCKINFO datachunkinfo = { 0 };
	MMCKINFO mmckinfo = { 0 };

	HMMIO hmmio = mmioOpen((LPSTR)FileName, &mmioinfo, MMIO_READ);
	if (!hmmio)
	{
		OutputDebugStringA("[音声読み込み失敗] ");
		OutputDebugStringA(FileName);
		OutputDebugStringA("\n");
		return false;
	}

	riffchunkinfo.fccType = mmioFOURCC('W', 'A', 'V', 'E');
	mmioDescend(hmmio, &riffchunkinfo, NULL, MMIO_FINDRIFF);

	mmckinfo.ckid = mmioFOURCC('f', 'm', 't', ' ');
	mmioDescend(hmmio, &mmckinfo, &riffchunkinfo, MMIO_FINDCHUNK);

	if (mmckinfo.cksize >= sizeof(WAVEFORMATEX))
	{
		mmioRead(hmmio, (HPSTR)&out->wfx, sizeof(out->wfx));
	}
	else
	{
		PCMWAVEFORMAT pcmwf = { 0 };
		mmioRead(hmmio, (HPSTR)&pcmwf, sizeof(pcmwf));
		memset(&out->wfx, 0x00, sizeof(out->wfx));
		memcpy(&out->wfx, &pcmwf, sizeof(pcmwf));
		out->wfx.cbSize = 0;
	}
	mmioAscend(hmmio, &mmckinfo, 0);

	datachunkinfo.ckid = mmioFOURCC('d', 'a', 't', 'a');
	mmioDescend(hmmio, &datachunkinfo, &riffchunkinfo, MMIO_FINDCHUNK);

	UINT32 buflen = datachunkinfo.cksize;
	out->data = new unsigned char[buflen];
	out->length = mmioRead(hmmio, (HPSTR)out->data, buflen);

	mmioClose(hmmio, 0);
	return true;
}

//==============================================================================
//先読みしてキャッシュに入れる(ロード画面のワーカーから呼ぶ)
//==============================================================================
void Audio::Preload(const char* FileName)
{
	//重いファイル読みは、鍵をかけずにやる(その間もメインスレッドは止まらない)
	WaveData wave;
	if (!ReadWave(FileName, &wave))
	{
		return;
	}

	//キャッシュに入れるところだけ鍵をかける
	std::lock_guard<std::mutex> lock(m_CacheMutex);
	if (m_Cache.find(FileName) != m_Cache.end())
	{
		delete[] wave.data;		// もう入っていたら、今読んだ方は捨てる
		return;
	}
	m_Cache[FileName] = wave;
}

//==============================================================================
//使われなかった先読みを捨てる
//==============================================================================
void Audio::ClearCache()
{
	std::lock_guard<std::mutex> lock(m_CacheMutex);
	for (auto& pair : m_Cache)
	{
		delete[] pair.second.data;
	}
	m_Cache.clear();
}

//==============================================================================
//読み込み(先読みしてあればそれを受け取る。無ければファイルから読む)
//==============================================================================
void Audio::Load(const char* FileName, TYPE type)
{
	WaveData wave;
	bool found = false;

	//キャッシュにあれば受け取る(データの持ち主がこの Audio に移るので、キャッシュからは消す)
	{
		std::lock_guard<std::mutex> lock(m_CacheMutex);
		auto it = m_Cache.find(FileName);
		if (it != m_Cache.end())
		{
			wave = it->second;
			m_Cache.erase(it);
			found = true;
		}
	}

	//無ければ今までどおりファイルから読む
	if (!found)
	{
		bool ok = ReadWave(FileName, &wave);
		assert(ok);
	}

	m_SoundData = wave.data;
	m_Length = wave.length;
	m_PlayLength = wave.length / wave.wfx.nBlockAlign;
	m_SampleRate = wave.wfx.nSamplesPerSec;
	m_Channels = wave.wfx.nChannels;
	m_BitsPerSample = wave.wfx.wBitsPerSample;

	// 曲は曲用、効果音は効果音用のサブミックスに流す
	IXAudio2SubmixVoice* output = m_SeSubmix;
	if (type == TYPE_MUSIC)
		output = m_MusicSubmix;
	XAUDIO2_SEND_DESCRIPTOR send = { 0, output };
	XAUDIO2_VOICE_SENDS     sendList = { 1, &send };

	// サウンドソース生成
	m_Xaudio->CreateSourceVoice(&m_SourceVoice, &wave.wfx, 0, XAUDIO2_DEFAULT_FREQ_RATIO, NULL, &sendList);
	assert(m_SourceVoice);
}


void Audio::Uninit()
{
	if (Conductor::GetAudio() == this)
		Conductor::Stop();

	m_SourceVoice->Stop();
	m_SourceVoice->DestroyVoice();

	delete[] m_SoundData;
}





void Audio::Play(bool Loop)
{
	m_SourceVoice->Stop();
	m_SourceVoice->FlushSourceBuffers();


	// バッファ設定
	XAUDIO2_BUFFER bufinfo;

	memset(&bufinfo, 0x00, sizeof(bufinfo));
	bufinfo.AudioBytes = m_Length;
	bufinfo.pAudioData = m_SoundData;
	bufinfo.PlayBegin = 0;
	bufinfo.PlayLength = m_PlayLength;

	// ループ設定
	if (Loop)
	{
		bufinfo.LoopBegin = 0;
		bufinfo.LoopLength = m_PlayLength;
		bufinfo.LoopCount = XAUDIO2_LOOP_INFINITE;
	}

	m_SourceVoice->SubmitSourceBuffer(&bufinfo, NULL);

/*
	float outputMatrix[4] = { 0.0f , 0.0f, 1.0f , 0.0f };
	m_SourceVoice->SetOutputMatrix(m_MasteringVoice, 2, 2, outputMatrix);
	//m_SourceVoice->SetVolume(0.1f);
*/


	// 再生
	m_SourceVoice->Start();

}

void Audio::PlayFrom(double startSec)
{
	// いったん止めて、キューに残っている音を捨てる
	m_SourceVoice->Stop();
	m_SourceVoice->FlushSourceBuffers();

	// 秒 → サンプル位置 に変換
	m_StartSample = (int)(startSec * m_SampleRate);
	if (m_StartSample < 0) m_StartSample = 0;
	if (m_StartSample >= m_PlayLength) return;   // 曲の長さを超えていたら何もしない

	XAUDIO2_BUFFER bufinfo{};                    // {} で全部0にする（memsetと同じ）
	bufinfo.AudioBytes = m_Length;
	bufinfo.pAudioData = m_SoundData;
	bufinfo.PlayBegin = m_StartSample;                  // ここから鳴らす
	bufinfo.PlayLength = m_PlayLength - m_StartSample;   // 残り全部

	// ★ここが重要：再生開始時点のカウンタを覚えておく
	XAUDIO2_VOICE_STATE state;
	m_SourceVoice->GetState(&state);
	m_BaseSamples = state.SamplesPlayed;

	m_SourceVoice->SubmitSourceBuffer(&bufinfo);
	m_SourceVoice->Start();
}

void Audio::Pause()
{
	m_SourceVoice->Stop();    // 一時停止（Flush しないので位置は保たれる）
}

void Audio::Resume()
{
	m_SourceVoice->Start();   // 続きから再生
}

double Audio::GetPlaybackTime() const
{
	if (m_SampleRate == 0) return 0.0;   // Load前なら0

	XAUDIO2_VOICE_STATE state;
	m_SourceVoice->GetState(&state);

	// 今回の再生で進んだサンプル数
	UINT64 played = state.SamplesPlayed - m_BaseSamples;

	// 開始位置 + 進んだ分 を秒に変換
	return (m_StartSample + played) / (double)m_SampleRate;
}

//=========================================
// 音量レベルを取得
//=========================================
float Audio::GetLevel(int count) const
{
	if (m_PlayLength == 0) return 0.0f;	// Load前なら0
	if(m_BitsPerSample != 16) return 0.0f;	// 16bit以外は未対応

	// 再生中のサンプル位置を取得
	XAUDIO2_VOICE_STATE state;
	m_SourceVoice->GetState(&state);
	UINT64 played = state.SamplesPlayed - m_BaseSamples;
	int now = (int)((m_StartSample + played)%m_PlayLength);

	const short* data = (const short*)m_SoundData; //16bitなのでshortにキャスト
	float sum = 0.0f;
	for (int i = 0; i < count; i++)
	{
		int fream = now + i;		// 現在のサンプル位置からcount個分のサンプルを取得
		if (fream < 0) { fream += m_PlayLength; }	//曲の最期から取る

		float l = data[fream * m_Channels] / 32768.0f;	// 左チャンネル
		float r = l;	// モノラルなら右も同じ値
		if (m_Channels >= 2) { r = data[fream * m_Channels + 1] / 32768.0f; }	// ステレオなら右チャンネルの値を取得	

		float mono = (l + r) * 0.5f;	// 左右の平均値を取る
		sum += mono * mono;	// 平方値を加算
	}
	return sqrtf(sum / count);	// 平均平方根を返す
}

