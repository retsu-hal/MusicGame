
#include "main.h"
#include "Audio.h"
#include "Conductor.h"
#include "Settings.h"




IXAudio2*				Audio::m_Xaudio = NULL;
IXAudio2MasteringVoice*	Audio::m_MasteringVoice = NULL;
IXAudio2SubmixVoice* Audio::m_MusicSubmix = NULL;
IXAudio2SubmixVoice* Audio::m_SeSubmix = NULL;		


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





void Audio::Load(const char *FileName, TYPE type)
{
	// サウンドデータ読込
	WAVEFORMATEX wfx = { 0 };


	{
		HMMIO hmmio = NULL;
		MMIOINFO mmioinfo = { 0 };
		MMCKINFO riffchunkinfo = { 0 };
		MMCKINFO datachunkinfo = { 0 };
		MMCKINFO mmckinfo = { 0 };
		UINT32 buflen;
		LONG readlen;


		hmmio = mmioOpen((LPSTR)FileName, &mmioinfo, MMIO_READ);
		if (!hmmio)
		{
			OutputDebugStringA("[音声読み込み失敗] ");
			OutputDebugStringA(FileName);
			OutputDebugStringA("\n");
		}
		assert(hmmio);

		riffchunkinfo.fccType = mmioFOURCC('W', 'A', 'V', 'E');
		mmioDescend(hmmio, &riffchunkinfo, NULL, MMIO_FINDRIFF);

		mmckinfo.ckid = mmioFOURCC('f', 'm', 't', ' ');
		mmioDescend(hmmio, &mmckinfo, &riffchunkinfo, MMIO_FINDCHUNK);

		if (mmckinfo.cksize >= sizeof(WAVEFORMATEX))
		{
			mmioRead(hmmio, (HPSTR)&wfx, sizeof(wfx));
		}
		else
		{
			PCMWAVEFORMAT pcmwf = { 0 };
			mmioRead(hmmio, (HPSTR)&pcmwf, sizeof(pcmwf));
			memset(&wfx, 0x00, sizeof(wfx));
			memcpy(&wfx, &pcmwf, sizeof(pcmwf));
			wfx.cbSize = 0;
		}
		mmioAscend(hmmio, &mmckinfo, 0);

		datachunkinfo.ckid = mmioFOURCC('d', 'a', 't', 'a');
		mmioDescend(hmmio, &datachunkinfo, &riffchunkinfo, MMIO_FINDCHUNK);



		buflen = datachunkinfo.cksize;
		m_SoundData = new unsigned char[buflen];
		readlen = mmioRead(hmmio, (HPSTR)m_SoundData, buflen);


		m_Length = readlen;
		m_PlayLength = readlen / wfx.nBlockAlign;


		mmioClose(hmmio, 0);
		m_SampleRate = wfx.nSamplesPerSec;

		m_Channels = wfx.nChannels;
		m_BitsPerSample = wfx.wBitsPerSample;
	}

	// 曲は曲用、効果音は効果音用のサブミックスに流す
	IXAudio2SubmixVoice* output = m_SeSubmix;
	if (type == TYPE_MUSIC)
		output = m_MusicSubmix;
	XAUDIO2_SEND_DESCRIPTOR send = { 0, output };
	XAUDIO2_VOICE_SENDS     sendList = { 1, &send };

	// サウンドソース生成
	m_Xaudio->CreateSourceVoice(&m_SourceVoice, &wfx, 0, XAUDIO2_DEFAULT_FREQ_RATIO, NULL, &sendList);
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

