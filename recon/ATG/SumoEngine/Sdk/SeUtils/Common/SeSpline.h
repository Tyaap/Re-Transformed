#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlSimd.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionSplineNode : public SeDefinitionTransformNode
{
public:
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F590
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00403230
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00403230
	virtual SeManagerBase* GetManager() const override; // 0x00403240
	virtual int GetManagerListVisible() override; // 0x00403260
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00403270
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403280
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005724E0
	virtual void InstanceDataAndHeirarchy(SeInstanceNode*, SeInstanceNode*, unsigned int) override; // 0x005729D0

	SeDefinitionSplineNode() { m_splineFlags = 0; }
	static SE_RTTI m_SE_RTTI;  // 0x00EAF0F8

	unsigned int m_splineFlags; // +0xD0
};

#include "SeSpline_Attributes.h"

// base SeSplinePoint
class SeDefinitionSplinePoint : public SeDefinitionTransformNode, public SeSplinePoint
{
public:
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F550
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00403070
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00403070
	virtual SeManagerBase* GetManager() const override; // 0x00403080
	virtual int GetManagerListVisible() override; // 0x004030A0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x004030B0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x004030C0
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00572400
	virtual void InstanceDataAndHeirarchy(SeInstanceNode*, SeInstanceNode*, unsigned int) override; // 0x005706F0

	static SE_RTTI m_SE_RTTI;  // 0x00EAD938

	// a point at the origin in the world's axes
	SeDefinitionSplinePoint()  // 0x004030D0
	{
		static const __m128 position = { 0.0f, 0.0f, 0.0f, 1.0f };
		static const __m128 normal = { 0.0f, 1.0f, 0.0f, 0.0f };
		static const __m128 tangent = { 0.0f, 0.0f, 1.0f, 0.0f };
		static const __m128 bitangent = { 1.0f, 0.0f, 0.0f, 0.0f };
		SlSimdMath::SlVec(position).Store(m_position);
		SlSimdMath::SlVec(normal).Store(m_normal);
		SlSimdMath::SlVec(tangent).Store(m_tangent);
		SlSimdMath::SlVec(bitangent).Store(m_bitangent);
		SlSimdMath::SlVec(tangent).Store(m_tangentH);
		m_roll = 0.0f;
	}
};

#include "SeCore/Common/Se_TDataArray.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeTArray.h"

class SeInstanceSplinePoint;
class SeManagerBase;
class SeMessageBase;
namespace SlSimdMath { class SlVector4; }

class SeInstanceSplineNode : public SeInstanceTransformNode
{
public:
	// m_splineFlags. Guessed: the name.
	enum
	{
		kSpline_Looped = 1
	};

	float GetSplineFrame(float t, SlSimdMath::SlMatrix4& frame, const Se_TDataArray<float>* lengths) const;  // 0x00570930
	SE_RTTI* GetSE_RTTI() const;  // 0x00570830
	SeManagerBase* GetManager() const;  // 0x00570840
	int GetManagerListVisible();  // 0x00570860
	unsigned int GetMetaFileSerialise() const;  // 0x00570870
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00570880
	float GetArcLength(int index, const Se_TDataArray<float>& lengths) const;  // 0x00570690
	void ReCachePointFrames(const Se_TPointerArray<SeInstanceSplinePoint>& points);  // 0x00572600
	float CacheArcLengths(Se_TDataArray<float>& lengths) const;  // 0x005716B0
	float CatmullRomSplineParameterFromArcLength(float t, float distance, Se_TDataArray<float>& lengths) const;  // 0x00570100
	int GetSegmentCount() const;  // 0x0056FC90
	float GetSplineLength() const;  // 0x0056FF30
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA2250
	int OnCreatedObjectFromFile();  // 0x0056F1F0
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x0056F670
	void OnMessage(SeMessageBase* message);  // 0x0056FB20
	SlSimdMath::SlVector4 GetSplinePos(float t, SlSimdMath::SlVector4* tangent) const;  // 0x0056FCB0
	SeInstanceSplineNode();  // 0x005707D0
	void NotifySplinePointDirty(SeInstanceSplinePoint* point);  // 0x00572740
	void OnChildRemoveFromGraph(const SePtr<SeNodeBase>& child);  // 0x00572C40

	Se_TDataArray<SlSimdMath::SlMatrix4> m_frames; // +0x160
	char m_unknown178[0x8];
	unsigned int m_splineFlags; // +0x180
	unsigned int m_debugColour; // +0x184
};

// base SeSplinePoint
class SeInstanceSplinePoint : public SeInstanceTransformNode, public SeSplinePoint
{
public:
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F570
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00403130
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00403130
	virtual SeManagerBase* GetManager() const override; // 0x00403140
	virtual int GetManagerListVisible() override; // 0x00403160
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00403170
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403180
	virtual void OnAddedToGraph() override; // 0x00572960

	static SE_RTTI m_SE_RTTI;  // 0x00EBA340

	// the same frame as the definition point
	SeInstanceSplinePoint()  // 0x00403190
	{
		static const __m128 position = { 0.0f, 0.0f, 0.0f, 1.0f };
		static const __m128 normal = { 0.0f, 1.0f, 0.0f, 0.0f };
		static const __m128 tangent = { 0.0f, 0.0f, 1.0f, 0.0f };
		static const __m128 bitangent = { 1.0f, 0.0f, 0.0f, 0.0f };
		SlSimdMath::SlVec(position).Store(m_position);
		SlSimdMath::SlVec(normal).Store(m_normal);
		SlSimdMath::SlVec(tangent).Store(m_tangent);
		SlSimdMath::SlVec(bitangent).Store(m_bitangent);
		SlSimdMath::SlVec(tangent).Store(m_tangentH);
		m_roll = 0.0f;
	}
};
