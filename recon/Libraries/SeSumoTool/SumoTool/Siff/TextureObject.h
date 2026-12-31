#pragma once
#include "ObjectEntry.h"

class CTextureObject : public CObjectEntry
{
public:
	virtual bool Render() override; // 0x00495E50
	virtual const void* GetData() const override; // 0x0049CD40
	virtual int GetLayer() const override; // 0x00495BE0
	virtual void SetLayer(int) override; // 0x00495BF0
	virtual int GetObjectSize() override; // 0x0049CE00
	virtual float GetObjectWidth() override; // 0x00495C00
	virtual float GetObjectHeight() override; // 0x00495C10
	virtual void FixupPointers() override; // 0x00495D50
	virtual bool GetCornerVerts(float*) const override; // 0x00496290
	virtual bool IsPointInsideObject(float, float) const override; // 0x00496410
	virtual void UpdateRenderProperties() override; // 0x00496010

	bool SetNewTexture(unsigned int id, const SiffLoadSet* scene);  // 0x00495F90

	CTextureObject(const Siff::Object::TableEntry* entry);  // 0x00495C20
	bool SetNewTexture(unsigned int id);  // 0x00495F00

	Siff::Object::TextureObject* m_pData; // +0x138
};
