#pragma once
// The screen transform of a 2D scene object (CObjectEntry): a 2 x 3 matrix in rows of three (x scale/rotation, y
// scale/rotation, translation in), and the sine and cosine of the last rotation angle, kept so an unchanged angle is
// not worked out again.
struct SiffTransform
{
	// the matrix's rotation part set to the angle's rotation; returns this
	SiffTransform* SetRotation(float angle);  // 0x00495A10
	// this transform followed by the other one
	void TransformBy(const SiffTransform& other);  // 0x00495A80
	// the other transform followed by this one
	void PreTransformBy(const SiffTransform& other);  // 0x00495B30

	float m_matrix[8]; // +0x00 the last two are not part of it: zero after a composition
	float m_angle; // +0x20
	float m_cos; // +0x24
	float m_sin; // +0x28
};
