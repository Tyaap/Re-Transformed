#pragma once
#include "ZeitgeistTypes.h"

class Racer;

class Zeitgeist
{
public:
	static int ZipBuffer(void* dest, unsigned int* destLength, const void* source, unsigned int sourceLength);  // 0x004A1BC0
	void RecordDirect(const SlSimdMath::SlMatrix4& matrix, int driveMode, float time);  // 0x00899250
	void FinishRecord();  // 0x00899560
	bool UnZipBuffer(const void* source, void* dest, unsigned int sourceLength, unsigned int* destLength);  // 0x008995E0
	bool Decompress(void* data, unsigned int size);  // 0x00899640
	void CopyFrom(const Zeitgeist& other);  // 0x00899C00
	void Reset();  // 0x00899E30
	void Record(Racer* racer, float time);  // 0x00899EF0
	int EndRecord();  // 0x00899F60
	bool LoadBuffer(unsigned int track, bool mirror);  // 0x00899FF0
	void Playback(float time, SlSimdMath::SlMatrix4* transform, int* split);  // 0x0089A060
	bool Compress(void* out, unsigned int outSize, unsigned int* written);  // 0x0089A540
	bool SaveBuffer(unsigned int track, float time, unsigned int character, bool mirrored);  // 0x0089AAB0
	unsigned int ReadCompressedBuffer(void* out);  // 0x0089AB40

	Racer* m_pRacer; // +0x0
	SpectreLocation m_samples[600]; // +0x10
	ZeitgeistModeChange m_modeChanges[8]; // +0x4B10
	float m_length; // +0x4B50
	int m_lastFrame; // +0x4B54
	float m_rate; // +0x4B58
	unsigned int m_characterHash; // +0x4B5C
	int m_lastDriveMode; // +0x4B60
	int m_numModeChanges; // +0x4B64
	float m_firstDistance; // +0x4B68
	float m_lastDistance; // +0x4B6C
};

#include "Doppelganger.h"

class Spectre
{
public:
	void Reset(Racer* racer);
	void Start();
	void Stop();
	~Spectre();  // 0x00899100
	Spectre();  // 0x0089A8F0
	void Update(float time);  // 0x0089A9D0

	Zeitgeist m_recording; // +0x0
	Doppelganger m_model; // +0x4B70
	float m_playback; // +0x4C00
	int m_playing; // +0x4C04
};

#include "Libraries/Race/Source/ServiceBase.h"

class SpectreService : public ServiceBase
{
public:
	virtual ~SpectreService(); // 0x00899AC0
	virtual void InitialiseService(); // 0x0089AFC0
	virtual void SetServiceObject(void* object); // 0x008991C0
	virtual void UpdateService(float); // 0x00899B00
	virtual void UpdateServicePostIntegrate(float deltaTime); // 0x0089AEF0
	virtual void Render(); // 0x0075B850
	virtual void OnGameStop(); // 0x00899A80

	float GetStaffTime(unsigned int ghost);  // 0x00899210
	float GetLeaderboardTime(unsigned int ghost);  // 0x00899230
	void ChangeDoppelgangerCharacter(unsigned int characterHash, unsigned int* leaderboardCharacter);  // 0x008999E0
	void UpdateDoppelgangerCharacter();  // 0x00899A50
	void StopRecording();  // 0x00899BE0
	void StartPlayback();  // 0x00899D60
	void StartStaffPlayback(int staff);  // 0x00899D90
	void EndStaffPlayback(int staff);  // 0x00899DD0
	void StartLeaderboardPlayback(int index);  // 0x00899DF0
	void StartRecord(float rate);  // 0x0089A910
	int EndRecord();  // 0x0089A940
	void SwapBuffers();  // 0x0089A950
	bool LoadPersonalBest(unsigned int track, bool mirror);  // 0x0089A960
	bool LoadStaff(void* data, int index);  // 0x0089A970
	bool LoadLeaderboard(void* data, int index);  // 0x0089A9A0
	void WriteDataToDisk(unsigned int, float time);  // 0x0089ABB0
	SpectreService();  // 0x0089AD80
	void Reset();  // 0x0089AE20
	void SavePersonalBest(unsigned int trackHash, float time, unsigned int characterHash, bool mirrored);  // 0x0089AF80
	unsigned int ReadCompressedDataBuffer(void* buffer);  // 0x0089AFB0

	Spectre m_ownSpectre; // +0x20
	Spectre m_staffSpectres[4]; // +0x4C30
	Spectre m_leaderboardSpectres[1]; // +0x17C70
	Zeitgeist m_recorder; // +0x1C880
	float m_recordClock; // +0x213F0
	int m_recording; // +0x213F4
	Racer* m_pRacer; // +0x213F8
};
