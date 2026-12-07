#pragma once
// Hand-written: the screen transform of a 2D scene object (CObjectEntry +0x104): a 2 x 3 matrix in
// rows of three (x scale/rotation, y scale/rotation, translation in +0x08 and +0x14), and the sine
// and cosine of the last rotation angle, kept so an unchanged angle is not worked out again.
struct SiffTransform
{
	// the matrix's rotation part set to the angle's rotation; returns this
	SiffTransform* SetRotation(float angle);                                // 0x00495A10
	// this transform followed by the other one
	void TransformBy(const SiffTransform& other);                           // 0x00495A80
	// the other transform followed by this one
	void PreTransformBy(const SiffTransform& other);                        // 0x00495B30

	float m_matrix[6];                                                      // +0x00
	float m_cleared[2];                                                     // +0x18 zero after a composition
	float m_angle;                                                          // +0x20
	float m_cos;                                                            // +0x24
	float m_sin;                                                            // +0x28
};
